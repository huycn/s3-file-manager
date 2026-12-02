#include "models/EntryListModel.h"

#include "core/Async.h"
#include "core/Format.h"
#include "core/OperationContext.h"
#include "core/ProviderRegistry.h"
#include "models/IconCache.h"

#include <QFileSystemWatcher>
#include <climits>
#include <QLocale>
#include <QMutex>
#include <QFont>
#include <QGuiApplication>
#include <QMimeDatabase>
#include <QPalette>

namespace s3fm {

namespace {

QVariant folderSizeToolTip(const EntryListModel::FolderSizeState& state)
{
    using Status = EntryListModel::FolderSizeState::Status;
    const FolderSize& size = state.size;
    switch (state.status) {
    case Status::None:
        return EntryListModel::tr("Press Space to calculate the folder size");
    case Status::Queued:
        return EntryListModel::tr("Waiting to calculate the folder size");
    case Status::Running:
        return EntryListModel::tr("Counting… %1 so far (%2)")
            .arg(formatSize(size.bytes), EntryListModel::tr("%n file(s)", nullptr, int(qMin<qint64>(size.files, INT_MAX))));
    case Status::Done:
        return EntryListModel::tr("%1 (%2 bytes)\n%3, %4", "folder size: size, bytes, files, subfolders")
            .arg(formatSize(size.bytes), formatByteCount(size.bytes),
                 EntryListModel::tr("%n file(s)", nullptr, int(qMin<qint64>(size.files, INT_MAX))),
                 EntryListModel::tr("%n subfolder(s)", nullptr, int(qMin<qint64>(size.folders, INT_MAX))));
    case Status::Failed:
        return EntryListModel::tr("Cannot calculate the folder size: %1").arg(state.error);
    }
    return {};
}

} // namespace

// One running folder size calculation; the worker updates `progress`.
struct EntryListModel::SizeRun
{
    Location location;
    OperationContext ctx;
    QMutex mutex;
    FolderSize progress;
};

EntryListModel::EntryListModel(ProviderRegistry* registry, QObject* parent)
    : QAbstractTableModel(parent), m_registry(registry)
{
    m_refreshDebounce.setSingleShot(true);
    m_refreshDebounce.setInterval(300);
    connect(&m_refreshDebounce, &QTimer::timeout, this, [this] {
        if (!m_loading && m_location.isValid())
            refresh();
    });
    m_sizeTimer.setInterval(250);
    connect(&m_sizeTimer, &QTimer::timeout, this, &EntryListModel::updateFolderSizeRows);
}

EntryListModel::~EntryListModel()
{
    if (m_ctx)
        m_ctx->cancel();
    for (const auto& run : std::as_const(m_sizeRuns))
        run->ctx.cancel();
}

void EntryListModel::setLoading(bool loading)
{
    if (m_loading == loading)
        return;
    m_loading = loading;
    Q_EMIT loadingChanged(loading);
}

void EntryListModel::cancelLoading()
{
    if (m_ctx)
        m_ctx->cancel();
    ++m_generation; // ignore whatever is in flight
    m_pendingLocation = m_location;
    m_refreshBuffer.clear();
    setLoading(false);
}

void EntryListModel::setLocation(const Location& location)
{
    if (m_ctx)
        m_ctx->cancel();
    m_pendingLocation = location;
    requestPage(location, {}, LoadMode::Navigate);
}

void EntryListModel::refresh()
{
    if (!m_location.isValid() || m_results)
        return;
    if (m_ctx)
        m_ctx->cancel();
    m_pendingLocation = m_location;
    m_refreshBuffer.clear();
    if (auto provider = m_registry ? m_registry->providerFor(m_location) : nullptr)
        provider->invalidateCache(m_location);
    requestPage(m_location, {}, LoadMode::Refresh);
}

void EntryListModel::showResults(const Location& root)
{
    if (m_ctx)
        m_ctx->cancel();
    ++m_generation;
    m_refreshBuffer.clear();
    clearCompareMarks();
    clearFolderSizes();
    beginResetModel();
    m_results = true;
    m_location = root;
    m_pendingLocation = root;
    m_entries.clear();
    m_resultPaths.clear();
    m_nextToken.clear();
    m_hasParentRow = true;
    m_parentEntry = Entry{};
    m_parentEntry.name = QStringLiteral("..");
    m_parentEntry.location = root;
    m_parentEntry.type = Entry::Type::Directory;
    endResetModel();
    updateWatcher();
    setLoading(false);
}

void EntryListModel::appendResults(const EntryList& entries)
{
    if (!m_results || entries.isEmpty())
        return;
    const int first = rowOffset() + int(m_entries.size());
    beginInsertRows({}, first, first + int(entries.size()) - 1);
    for (const Entry& e : entries) {
        m_entries.push_back(e);
        m_resultPaths.push_back(m_location.relativePathTo(e.location));
    }
    endInsertRows();
}

void EntryListModel::removeResults(const std::function<bool(const Entry&)>& remove)
{
    if (!m_results)
        return;
    for (qsizetype i = m_entries.size() - 1; i >= 0; --i) {
        if (!remove(m_entries[i]))
            continue;
        // Contiguous runs are removed together.
        qsizetype from = i;
        while (from > 0 && remove(m_entries[from - 1]))
            --from;
        beginRemoveRows({}, rowOffset() + int(from), rowOffset() + int(i));
        m_entries.remove(from, i - from + 1);
        m_resultPaths.remove(from, i - from + 1);
        endRemoveRows();
        i = from;
    }
}

QString EntryListModel::displayPath(int row) const
{
    if (m_results && !isParentRow(row))
        return m_resultPaths.at(row - rowOffset());
    return entryAt(row).name;
}

void EntryListModel::setListOptions(const ListOptions& options)
{
    if (options == m_options)
        return;
    m_options = options;
    if (m_location.isValid())
        refresh();
}

bool EntryListModel::showsVersions() const
{
    if (m_options.isDefault() || !m_registry || m_results)
        return false;
    auto provider = m_registry->providerFor(m_location);
    return provider && provider->capabilities(m_location).testFlag(Capability::Versions);
}

void EntryListModel::requestPage(const Location& location, const QString& token, LoadMode mode)
{
    const quint64 generation = ++m_generation;
    auto provider = m_registry ? m_registry->providerFor(location) : nullptr;
    if (!provider) {
        setLoading(false);
        m_pendingLocation = m_location;
        Q_EMIT loadFailed(location, Error::make(ErrorCode::NotFound,
                                                tr("No provider for %1").arg(location.displayString())));
        return;
    }
    setLoading(true);
    auto ctx = std::make_shared<OperationContext>();
    m_ctx = ctx;
    const ListOptions options =
        provider->capabilities(location).testFlag(Capability::Versions) ? m_options : ListOptions();
    runIo([provider, location, token, ctx, options] {
        return options.isDefault() ? provider->list(location, token, *ctx)
                                   : provider->listWithOptions(location, token, options, *ctx);
    }).then(this, [this, generation, mode, location](Result<ListPage> result) {
        handlePage(generation, mode, location, std::move(result));
    });
}

void EntryListModel::handlePage(quint64 generation, LoadMode mode, const Location& location,
                                Result<ListPage> result)
{
    if (generation != m_generation)
        return; // superseded
    if (!result) {
        setLoading(false);
        m_refreshBuffer.clear();
        m_pendingLocation = m_location;
        if (!result.error().isCancelled())
            Q_EMIT loadFailed(location, result.error());
        return;
    }
    ListPage page = std::move(result).value();
    m_nextToken = page.nextPageToken;

    switch (mode) {
    case LoadMode::Navigate: {
        clearCompareMarks();
        clearFolderSizes();
        beginResetModel();
        m_results = false;
        m_resultPaths.clear();
        m_location = location;
        m_entries = std::move(page.entries);
        const Location parentLocation = location.parent();
        m_hasParentRow = parentLocation.isValid();
        m_parentEntry = Entry{};
        m_parentEntry.name = QStringLiteral("..");
        m_parentEntry.location = parentLocation;
        m_parentEntry.type = Entry::Type::Directory;
        endResetModel();
        updateWatcher();
        Q_EMIT locationChanged(m_location);
        break;
    }
    case LoadMode::Append: {
        if (!page.entries.isEmpty()) {
            const int first = rowOffset() + int(m_entries.size());
            beginInsertRows({}, first, first + int(page.entries.size()) - 1);
            m_entries.append(std::move(page.entries));
            endInsertRows();
        }
        break;
    }
    case LoadMode::Refresh:
        m_refreshBuffer.append(std::move(page.entries));
        if (!m_nextToken.isEmpty() && m_refreshBuffer.size() < m_autoLoadLimit) {
            requestPage(location, m_nextToken, LoadMode::Refresh);
            return;
        }
        applyRefresh(std::exchange(m_refreshBuffer, {}));
        break;
    }

    if (mode != LoadMode::Refresh && !m_nextToken.isEmpty() && m_entries.size() < m_autoLoadLimit) {
        requestPage(location, m_nextToken, LoadMode::Append);
        return;
    }
    setLoading(false);
    Q_EMIT loadFinished();
}

void EntryListModel::applyRefresh(EntryList fresh)
{
    // Rows are identified by name, plus the version id in versions views.
    auto rowKey = [](const Entry& e) {
        return e.versionId.isEmpty() ? e.name : e.name + u'\n' + e.versionId;
    };
    QHash<QString, qsizetype> freshByName;
    freshByName.reserve(fresh.size());
    for (qsizetype i = 0; i < fresh.size(); ++i)
        freshByName.insert(rowKey(fresh[i]), i);

    bool changed = false;
    // 1. Remove rows that disappeared.
    QList<qsizetype> gone; // ascending
    for (qsizetype i = 0; i < m_entries.size(); ++i) {
        if (!freshByName.contains(rowKey(m_entries[i])))
            gone.push_back(i);
    }
    if (!gone.isEmpty()) {
        changed = true;
        removeEntries(gone);
    }
    // 2. Update rows that still exist.
    QSet<QString> existing;
    existing.reserve(m_entries.size());
    for (qsizetype i = 0; i < m_entries.size(); ++i) {
        Entry& current = m_entries[i];
        existing.insert(rowKey(current));
        const Entry& updated = fresh[freshByName.value(rowKey(current))];
        if (updated.size != current.size || updated.modified != current.modified ||
            updated.type != current.type || updated.etag != current.etag ||
            updated.storageClass != current.storageClass || updated.isLatest != current.isLatest) {
            current = updated;
            changed = true;
            const int row = rowOffset() + int(i);
            Q_EMIT dataChanged(index(row, 0), index(row, ColumnCount - 1));
        }
    }
    // 3. Append new rows.
    EntryList added;
    for (Entry& e : fresh) {
        if (!existing.contains(rowKey(e)))
            added.push_back(std::move(e));
    }
    if (!added.isEmpty()) {
        changed = true;
        const int first = rowOffset() + int(m_entries.size());
        beginInsertRows({}, first, first + int(added.size()) - 1);
        m_entries.append(std::move(added));
        endInsertRows();
    }
    if (changed)
        clearCompareMarks();
}

void EntryListModel::removeEntries(const QList<qsizetype>& indexes)
{
    // Runs of adjacent entries, as [first, last] pairs.
    QList<std::pair<qsizetype, qsizetype>> runs;
    for (qsizetype i : indexes) {
        if (!runs.isEmpty() && runs.last().second + 1 == i)
            runs.last().second = i;
        else
            runs.push_back({i, i});
    }
    const int offset = rowOffset();
    if (runs.size() <= kMaxRemoveSignals) {
        // From the bottom, so the row numbers of the other runs stay valid.
        for (auto it = runs.crbegin(); it != runs.crend(); ++it) {
            beginRemoveRows({}, offset + int(it->first), offset + int(it->second));
            m_entries.remove(it->first, it->second - it->first + 1);
            endRemoveRows();
        }
        return;
    }
    // Scattered removals: every run would shift the rest of the list in this model, the
    // proxy and the view (quadratic on large listings), so they go in one layout change.
    // Persistent indexes (selection, current row) move along; those of removed rows become
    // invalid.
    Q_EMIT layoutAboutToBeChanged();
    QList<int> newRow(m_entries.size(), -1);
    EntryList kept;
    kept.reserve(m_entries.size() - indexes.size());
    qsizetype next = 0;
    for (qsizetype i = 0; i < m_entries.size(); ++i) {
        if (next < indexes.size() && indexes[next] == i) {
            ++next;
            continue;
        }
        newRow[i] = offset + int(kept.size());
        kept.push_back(std::move(m_entries[i]));
    }
    m_entries = std::move(kept);
    const QModelIndexList from = persistentIndexList();
    QModelIndexList to;
    to.reserve(from.size());
    for (const QModelIndex& idx : from) {
        const int oldEntry = idx.row() - offset;
        if (oldEntry < 0)
            to.push_back(idx); // ".."
        else if (newRow.value(oldEntry, -1) < 0)
            to.push_back(QModelIndex());
        else
            to.push_back(index(newRow[oldEntry], idx.column()));
    }
    changePersistentIndexList(from, to);
    Q_EMIT layoutChanged();
}

void EntryListModel::setCompareMarks(QHash<QString, CompareMark> marks)
{
    m_compareMarks = std::move(marks);
    if (rowCount() > 0)
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, ColumnCount - 1));
}

void EntryListModel::clearCompareMarks()
{
    if (m_compareMarks.isEmpty())
        return;
    m_compareMarks.clear();
    if (rowCount() > 0)
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, ColumnCount - 1));
    Q_EMIT compareMarksCleared();
}

CompareMark EntryListModel::compareMark(int row) const
{
    if (m_compareMarks.isEmpty() || isParentRow(row) || row < 0 || row >= rowCount())
        return {};
    return m_compareMarks.value(displayPath(row));
}


// ---------------------------------------------------------------------------
// Folder sizes
// ---------------------------------------------------------------------------

int EntryListModel::calculateFolderSizes(const QList<int>& rows)
{
    int started = 0;
    for (int row : rows) {
        if (row < 0 || row >= rowCount() || isParentRow(row))
            continue;
        const Entry& e = entryAt(row);
        if (e.type != Entry::Type::Directory && e.type != Entry::Type::Bucket)
            continue;
        const QString key = e.location.toString();
        FolderSizeState& state = m_folderSizes[key];
        if (state.status != FolderSizeState::Status::None && state.status != FolderSizeState::Status::Failed)
            continue;
        state = FolderSizeState{FolderSizeState::Status::Queued, {}, {}};
        m_sizeQueue.push_back(e.location);
        emitSizeChanged(key);
        ++started;
    }
    if (started > 0) {
        startQueuedFolderSizes();
        Q_EMIT folderSizesChanged();
    }
    return started;
}

void EntryListModel::startQueuedFolderSizes()
{
    while (m_sizeRuns.size() < kMaxConcurrentFolderSizes && !m_sizeQueue.isEmpty()) {
        const Location location = m_sizeQueue.takeFirst();
        const QString key = location.toString();
        auto provider = m_registry ? m_registry->providerFor(location) : nullptr;
        if (!provider) {
            m_folderSizes[key] = FolderSizeState{FolderSizeState::Status::Failed, {},
                                                 tr("No provider for %1").arg(location.displayString())};
            emitSizeChanged(key);
            continue;
        }
        auto run = std::make_shared<SizeRun>();
        run->location = location;
        m_sizeRuns.insert(key, run);
        m_folderSizes[key].status = FolderSizeState::Status::Running;
        emitSizeChanged(key);
        runIo([provider, run] {
            return calculateFolderSize(*provider, run->location, run->ctx, [&run](const FolderSize& size) {
                QMutexLocker lock(&run->mutex);
                run->progress = size;
            });
        }).then(this, [this, run](const Result<FolderSize>& result) { finishFolderSize(run, result); });
    }
    if (m_sizeRuns.isEmpty())
        m_sizeTimer.stop();
    else if (!m_sizeTimer.isActive())
        m_sizeTimer.start();
}

void EntryListModel::finishFolderSize(const std::shared_ptr<SizeRun>& run, const Result<FolderSize>& result)
{
    const QString key = run->location.toString();
    if (m_sizeRuns.value(key) != run)
        return; // cancelled or cleared meanwhile
    m_sizeRuns.remove(key);
    if (result)
        m_folderSizes[key] = FolderSizeState{FolderSizeState::Status::Done, result.value(), {}};
    else if (result.error().isCancelled())
        m_folderSizes.remove(key);
    else
        m_folderSizes[key] = FolderSizeState{FolderSizeState::Status::Failed, {}, result.error().toString()};
    emitSizeChanged(key);
    startQueuedFolderSizes();
    Q_EMIT folderSizesChanged();
}

void EntryListModel::cancelFolderSizes()
{
    if (!isCalculatingFolderSizes())
        return;
    QStringList keys;
    for (auto it = m_sizeRuns.cbegin(); it != m_sizeRuns.cend(); ++it) {
        it.value()->ctx.cancel();
        keys.push_back(it.key());
    }
    for (const Location& l : std::as_const(m_sizeQueue))
        keys.push_back(l.toString());
    m_sizeRuns.clear();
    m_sizeQueue.clear();
    m_sizeTimer.stop();
    for (const QString& key : std::as_const(keys)) {
        m_folderSizes.remove(key);
        emitSizeChanged(key);
    }
    Q_EMIT folderSizesChanged();
}

void EntryListModel::clearFolderSizes()
{
    if (m_folderSizes.isEmpty() && !isCalculatingFolderSizes())
        return;
    for (const auto& run : std::as_const(m_sizeRuns))
        run->ctx.cancel();
    m_sizeRuns.clear();
    m_sizeQueue.clear();
    m_sizeTimer.stop();
    m_folderSizes.clear();
    if (rowCount() > 0)
        Q_EMIT dataChanged(index(0, SizeColumn), index(rowCount() - 1, SizeColumn));
    Q_EMIT folderSizesChanged();
}

void EntryListModel::updateFolderSizeRows()
{
    for (auto it = m_sizeRuns.cbegin(); it != m_sizeRuns.cend(); ++it) {
        FolderSize progress;
        {
            QMutexLocker lock(&it.value()->mutex);
            progress = it.value()->progress;
        }
        FolderSizeState& state = m_folderSizes[it.key()];
        if (state.size == progress)
            continue;
        state.size = progress;
        emitSizeChanged(it.key());
    }
}

void EntryListModel::emitSizeChanged(const QString& key)
{
    for (qsizetype i = 0; i < m_entries.size(); ++i) {
        if (m_entries[i].isDirectory() && m_entries[i].location.toString() == key) {
            const QModelIndex idx = index(rowOffset() + int(i), SizeColumn);
            Q_EMIT dataChanged(idx, idx);
        }
    }
}

EntryListModel::FolderSizeState EntryListModel::folderSize(int row) const
{
    if (m_folderSizes.isEmpty() || row < 0 || row >= rowCount() || isParentRow(row))
        return {};
    const Entry& e = entryAt(row);
    if (!e.isDirectory())
        return {};
    return m_folderSizes.value(e.location.toString());
}

qint64 EntryListModel::effectiveSize(const Entry& entry) const
{
    if (!entry.isDirectory())
        return entry.size;
    if (m_folderSizes.isEmpty())
        return -1;
    const FolderSizeState state = m_folderSizes.value(entry.location.toString());
    return state.status == FolderSizeState::Status::Done ? state.size.bytes : -1;
}

qint64 EntryListModel::effectiveSize(int row) const
{
    if (row < 0 || row >= rowCount() || isParentRow(row))
        return -1;
    return effectiveSize(entryAt(row));
}

void EntryListModel::setWatchLocalChanges(bool watch)
{
    m_watchLocal = watch;
    updateWatcher();
}

void EntryListModel::updateWatcher()
{
    if (m_watcher && !m_watcher->directories().isEmpty())
        m_watcher->removePaths(m_watcher->directories());
    if (!m_watchLocal || m_results || !m_location.isLocal() || m_location.localPath().isEmpty())
        return;
    if (!m_watcher) {
        m_watcher = new QFileSystemWatcher(this);
        connect(m_watcher, &QFileSystemWatcher::directoryChanged, this,
                [this] { m_refreshDebounce.start(); });
    }
    m_watcher->addPath(m_location.localPath());
}

const Entry& EntryListModel::entryAt(int row) const
{
    if (isParentRow(row))
        return m_parentEntry;
    return m_entries.at(row - rowOffset());
}

int EntryListModel::rowForName(const QString& name) const
{
    if (name == u".." && m_hasParentRow)
        return 0;
    for (qsizetype i = 0; i < m_entries.size(); ++i) {
        if (m_entries[i].name == name)
            return rowOffset() + int(i);
    }
    return -1;
}

int EntryListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : rowOffset() + int(m_entries.size());
}

int EntryListModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QString EntryListModel::typeName(const Entry& entry) const
{
    switch (entry.type) {
    case Entry::Type::Bucket:
        return tr("Bucket");
    case Entry::Type::Connection:
        return tr("Connection");
    case Entry::Type::Directory:
        return tr("Folder");
    case Entry::Type::File:
        break;
    }
    const qsizetype dot = entry.name.lastIndexOf(u'.');
    const QString suffix = dot > 0 ? entry.name.mid(dot + 1).toLower() : QString();
    if (auto it = m_typeNames.constFind(suffix); it != m_typeNames.cend())
        return it.value();
    static const QMimeDatabase db;
    QString name = suffix.isEmpty() ? tr("File")
                                    : db.mimeTypeForFile(entry.name, QMimeDatabase::MatchExtension).comment();
    if (name.isEmpty() || db.mimeTypeForFile(entry.name, QMimeDatabase::MatchExtension).isDefault())
        name = suffix.isEmpty() ? tr("File") : tr("%1 file").arg(suffix.toUpper());
    m_typeNames.insert(suffix, name);
    return name;
}

QColor EntryListModel::compareColor(CompareState state)
{
    // Mid tones that read on light and dark backgrounds.
    switch (state) {
    case CompareState::Unique:
        return QColor(0x3d, 0x8e, 0xda);
    case CompareState::Newer:
        return QColor(0x3a, 0xa6, 0x55);
    case CompareState::Older:
        return QColor(0xd0, 0x8a, 0x1e);
    case CompareState::Different:
    case CompareState::Conflict:
        return QColor(0xd9, 0x53, 0x4f);
    case CompareState::Same:
        return QGuiApplication::palette().color(QPalette::Disabled, QPalette::Text);
    case CompareState::None:
        break;
    }
    return {};
}

QVariant EntryListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount())
        return {};
    const int row = index.row();
    const Entry& e = entryAt(row);
    const bool parentRow = isParentRow(row);

    switch (role) {
    case EntryRole:
        return QVariant::fromValue(e);
    case IsParentRole:
        return parentRow;
    case IsDirectoryRole:
        return e.isDirectory();
    case IsHiddenRole:
        return e.hidden;
    case Qt::DisplayRole:
    case Qt::EditRole:
        switch (index.column()) {
        case NameColumn: {
            const QString name = displayPath(row);
            const QString label = e.metadata.value(QStringLiteral("label"));
            return label.isEmpty() ? name : QStringLiteral("%1 (%2)").arg(name, label);
        }
        case SizeColumn:
            if (parentRow)
                return tr("<UP>");
            if (e.isDirectory()) {
                const FolderSizeState state = folderSize(row);
                switch (state.status) {
                case FolderSizeState::Status::Queued:
                    return QStringLiteral("…");
                case FolderSizeState::Status::Running:
                    return tr("%1…", "folder size while counting").arg(formatSize(state.size.bytes));
                case FolderSizeState::Status::Done:
                    return formatSize(state.size.bytes);
                case FolderSizeState::Status::Failed:
                    return tr("<ERROR>", "folder size could not be calculated");
                case FolderSizeState::Status::None:
                    break;
                }
                if (e.type == Entry::Type::Directory)
                    return tr("<DIR>");
            }
            return formatSize(e.size);
        case ModifiedColumn:
            return formatDateTime(e.modified);
        case TypeColumn:
            return parentRow ? QString() : typeName(e);
        case StorageClassColumn:
            return e.storageClass;
        case EtagColumn:
            return e.etag;
        case CompareColumn:
            return compareMark(row).label();
        case VersionColumn:
            if (e.versionId.isEmpty() || parentRow)
                return {};
            if (e.isDeleteMarker)
                return e.isLatest ? tr("Delete marker (deleted)") : tr("Delete marker");
            return e.isLatest ? tr("%1 (current)").arg(e.versionId) : e.versionId;
        default:
            break;
        }
        return {};
    case SortRole:
        switch (index.column()) {
        case NameColumn:
            return displayPath(row);
        case SizeColumn:
            return parentRow ? qint64(-1) : effectiveSize(e);
        case ModifiedColumn:
            return e.modified;
        case CompareColumn:
            return int(compareMark(row).state);
        default:
            return data(index, Qt::DisplayRole);
        }
    case Qt::DecorationRole:
        if (index.column() != NameColumn)
            return {};
        return parentRow ? IconCache::instance().parentIcon() : IconCache::instance().iconFor(e);
    case Qt::TextAlignmentRole:
        if (index.column() == SizeColumn)
            return QVariant::fromValue(Qt::AlignRight | Qt::AlignVCenter);
        return {};
    case Qt::ForegroundRole:
        if (index.column() == CompareColumn) {
            const QColor color = compareColor(compareMark(row).state);
            if (color.isValid())
                return color;
        }
        if (e.hidden || (!e.versionId.isEmpty() && (!e.isLatest || e.isDeleteMarker)))
            return QGuiApplication::palette().brush(QPalette::Disabled, QPalette::Text);
        return {};
    case Qt::FontRole:
        if (e.isDeleteMarker) {
            QFont f;
            f.setItalic(true);
            f.setStrikeOut(true);
            return f;
        }
        return {};
    case Qt::ToolTipRole:
        if (index.column() == CompareColumn) {
            const QString text = compareMark(row).description();
            return text.isEmpty() ? QVariant() : QVariant(text);
        }
        if (index.column() == SizeColumn && !parentRow && e.isDirectory())
            return folderSizeToolTip(folderSize(row));
        if (parentRow || index.column() != NameColumn)
            return {};
        if (e.isSymlink)
            return tr("%1\n→ %2").arg(e.location.displayString(), e.symlinkTarget);
        return e.location.displayString();
    default:
        return {};
    }
}

QVariant EntryListModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal)
        return {};
    if (role == Qt::TextAlignmentRole && section == SizeColumn)
        return QVariant::fromValue(Qt::AlignRight | Qt::AlignVCenter);
    if (role != Qt::DisplayRole)
        return {};
    switch (section) {
    case NameColumn:
        return tr("Name");
    case SizeColumn:
        return tr("Size");
    case ModifiedColumn:
        return tr("Modified");
    case TypeColumn:
        return tr("Type");
    case StorageClassColumn:
        return tr("Storage class");
    case EtagColumn:
        return tr("ETag");
    case VersionColumn:
        return tr("Version");
    case CompareColumn:
        return tr("Comparison");
    default:
        break;
    }
    return {};
}

Qt::ItemFlags EntryListModel::flags(const QModelIndex& index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;
    Qt::ItemFlags f = Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemNeverHasChildren;
    if (!isParentRow(index.row()) && entryAt(index.row()).type != Entry::Type::Connection)
        f |= Qt::ItemIsDragEnabled;
    return f;
}

bool EntryListModel::canFetchMore(const QModelIndex& parent) const
{
    return !parent.isValid() && !m_loading && !m_nextToken.isEmpty();
}

void EntryListModel::fetchMore(const QModelIndex& parent)
{
    if (canFetchMore(parent))
        requestPage(m_location, m_nextToken, LoadMode::Append);
}

} // namespace s3fm
