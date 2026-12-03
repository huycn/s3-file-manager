#include "ui/panel/EntryMimeData.h"

#include "connections/S3Urls.h"
#include "core/Async.h"
#include "core/Format.h"
#include "core/Logging.h"
#include "core/OperationContext.h"
#include "core/PrivateFiles.h"
#include "core/Provider.h"
#include "transfer/LocalExport.h"

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFutureWatcher>
#include <QProgressDialog>
#include <QTimer>
#include <QUrl>
#include <QUuid>

#include <atomic>

namespace s3fm {

namespace {

constexpr QLatin1StringView kUriList("text/uri-list");
constexpr QLatin1StringView kText("text/plain");
constexpr qint64 kGiB = 1024LL * 1024 * 1024;
std::atomic<qint64> g_maxExportBytes{kGiB};

// Private (0700) folder for drag exports; removed when the program exits. The files in
// it keep the usual permissions, as drop targets copy them out with their permissions.
PrivateTempDir& exportRoot()
{
    static PrivateTempDir root(kDragTempPrefix);
    return root;
}

} // namespace

struct EntryMimeData::Export
{
    OperationContext ctx;
    ExportProgress progress;
    QString dir;
    QFuture<Result<QStringList>> future;
    bool started = false;
    bool requested = false;
};

QString EntryMimeData::entriesFormat()
{
    return QStringLiteral("application/x-s3fm-entries");
}

qint64 EntryMimeData::maxExportBytes()
{
    return g_maxExportBytes;
}

void EntryMimeData::setMaxExportBytes(qint64 bytes)
{
    g_maxExportBytes = bytes;
}

EntryMimeData::EntryMimeData(EntryList entries, Location sourceDir, std::shared_ptr<Provider> provider)
    : m_entries(std::move(entries)), m_sourceDir(std::move(sourceDir)), m_provider(std::move(provider)),
      m_export(std::make_shared<Export>())
{
    m_remote = std::any_of(m_entries.cbegin(), m_entries.cend(), [](const Entry& e) { return !e.location.isLocal(); });
    setData(entriesFormat(), QByteArray::number(QCoreApplication::applicationPid()));
    if (!m_remote) {
        QList<QUrl> urls;
        QStringList paths;
        for (const Entry& e : std::as_const(m_entries)) {
            urls.push_back(QUrl::fromLocalFile(e.location.localPath()));
            paths.push_back(QDir::toNativeSeparators(e.location.localPath()));
        }
        setUrls(urls);
        setText(paths.join(u'\n'));
    }
}

EntryMimeData::~EntryMimeData()
{
    dragFinished();
}

const EntryMimeData* EntryMimeData::fromThisProcess(const QMimeData* data)
{
    return qobject_cast<const EntryMimeData*>(data);
}

QStringList EntryMimeData::formats() const
{
    if (!m_remote)
        return QMimeData::formats();
    return {entriesFormat(), QString(kUriList), QString(kText)};
}

bool EntryMimeData::hasFormat(const QString& mimeType) const
{
    return formats().contains(mimeType);
}

QString EntryMimeData::exportDir() const
{
    return m_export->dir;
}

bool EntryMimeData::exportRequested() const
{
    return m_export->requested;
}

QString EntryMimeData::exportError() const
{
    const Export& ex = *m_export;
    if (!ex.requested || !ex.started || !ex.future.isFinished())
        return {};
    const Result<QStringList> result = ex.future.result();
    if (result || result.error().isCancelled())
        return {};
    return result.error().toString();
}

void EntryMimeData::startExport()
{
    Export& ex = *m_export;
    if (!m_remote || ex.started || !m_provider)
        return;
    ex.started = true;
    if (!exportRoot().isValid()) {
        ex.future = QtFuture::makeReadyValueFuture(Result<QStringList>(
            Error::make(ErrorCode::Io, tr("Cannot create a temporary folder"), exportRoot().errorString())));
        return;
    }
    ex.dir = exportRoot().path() + u'/' + QUuid::createUuid().toString(QUuid::Id128).left(12);
    if (!QDir().mkpath(ex.dir)) {
        ex.future = QtFuture::makeReadyValueFuture(
            Result<QStringList>(Error::make(ErrorCode::Io, tr("Cannot create a temporary folder"), ex.dir)));
        return;
    }
    ex.future = runIo([provider = m_provider, entries = m_entries, state = m_export, max = maxExportBytes()] {
        return exportToLocal(*provider, entries, state->dir, state->ctx, &state->progress, max);
    });
}

Result<QList<QUrl>> EntryMimeData::exportedUrls() const
{
    auto* self = const_cast<EntryMimeData*>(this);
    self->startExport();
    Export& ex = *m_export;
    ex.requested = true;
    if (!ex.started)
        return Error::make(ErrorCode::Unsupported, tr("Nothing to download"));
    if (!ex.future.isFinished()) {
        QProgressDialog dialog(tr("Downloading for the drop…"), tr("Cancel"), 0, 1000, m_dialogParent);
        dialog.setWindowTitle(tr("Drag and Drop"));
        dialog.setWindowModality(Qt::ApplicationModal);
        dialog.setMinimumDuration(400);
        dialog.setAutoClose(false);
        dialog.setAutoReset(false);
        QEventLoop loop;
        QFutureWatcher<Result<QStringList>> watcher;
        QObject::connect(&watcher, &QFutureWatcherBase::finished, &loop, &QEventLoop::quit);
        QObject::connect(&dialog, &QProgressDialog::canceled, &loop, [state = m_export] { state->ctx.cancel(); });
        QTimer poll;
        QObject::connect(&poll, &QTimer::timeout, &dialog, [&dialog, state = m_export] {
            const qint64 total = state->progress.bytesTotal;
            const qint64 done = state->progress.bytesDone;
            if (total < 0) {
                dialog.setLabelText(tr("Listing folders to download…"));
                return;
            }
            dialog.setLabelText(tr("Downloading for the drop: %1 of %2…").arg(formatSize(done), formatSize(total)));
            dialog.setValue(total > 0 ? int(std::min<qint64>(1000, done * 1000 / total)) : 0);
        });
        poll.start(100);
        watcher.setFuture(ex.future);
        if (!ex.future.isFinished())
            loop.exec();
    }
    const Result<QStringList> result = ex.future.result();
    if (!result)
        return result.error();
    QList<QUrl> urls;
    for (const QString& path : result.value())
        urls.push_back(QUrl::fromLocalFile(path));
    return urls;
}

void EntryMimeData::dragFinished()
{
    Export& ex = *m_export;
    if (!ex.started || ex.dir.isEmpty())
        return;
    const bool keep = ex.requested && ex.future.isFinished() && ex.future.result().ok();
    if (keep)
        return;
    ex.ctx.cancel();
    // Remove what was downloaded once the worker has stopped.
    ex.future.then([dir = ex.dir](const Result<QStringList>&) { QDir(dir).removeRecursively(); });
    ex.dir.clear();
}

QVariant EntryMimeData::retrieveData(const QString& mimeType, QMetaType type) const
{
    if (!m_remote)
        return QMimeData::retrieveData(mimeType, type);
    if (mimeType == kUriList) {
        const auto urls = exportedUrls();
        if (!urls) {
            if (!urls.error().isCancelled())
                qCWarning(lcUi) << "Drag export failed:" << urls.error().toString();
            return {};
        }
        QVariantList list;
        for (const QUrl& url : urls.value())
            list.push_back(url);
        return list;
    }
    if (mimeType == kText) {
        QStringList uris;
        for (const Entry& e : m_entries)
            uris.push_back(e.location.isS3() ? s3urls::s3Uri(e.location) : e.location.displayString());
        return uris.join(u'\n');
    }
    return QMimeData::retrieveData(mimeType, type);
}

} // namespace s3fm
