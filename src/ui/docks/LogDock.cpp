#include "ui/docks/LogDock.h"

#include "ui/Theme.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QSaveFile>
#include <QScrollBar>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <algorithm>

// Qt 6.10 replaced invalidateRowsFilter() with begin/endFilterChange(); support both.
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#define S3FM_BEGIN_FILTER_CHANGE() beginFilterChange()
#define S3FM_END_FILTER_CHANGE() endFilterChange(QSortFilterProxyModel::Direction::Rows)
#else
#define S3FM_BEGIN_FILTER_CHANGE() (void)0
#define S3FM_END_FILTER_CHANGE() invalidateRowsFilter()
#endif

namespace s3fm {

// --- LogModel ------------------------------------------------------------------------

LogModel::LogModel(LogBuffer* buffer, QObject* parent) : QAbstractTableModel(parent), m_buffer(buffer)
{
    connect(buffer, &LogBuffer::entriesAdded, this, &LogModel::fetchNew);
    connect(buffer, &LogBuffer::cleared, this, &LogModel::reset);
    fetchNew();
}

int LogModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

int LogModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant LogModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const LogEntry& e = m_entries.at(index.row());
    if (role == SeverityRole)
        return logSeverity(e.type);
    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case TimeColumn:
            return e.time.toString(QStringLiteral("HH:mm:ss.zzz"));
        case LevelColumn:
            return logLevelName(e.type);
        case CategoryColumn:
            return e.category;
        case MessageColumn: {
            QString text = e.message;
            text.replace(u'\n', u' ');
            return text;
        }
        default:
            return {};
        }
    }
    if (role == Qt::ToolTipRole) {
        if (index.column() == TimeColumn)
            return e.time.toString(Qt::ISODateWithMs);
        if (index.column() == MessageColumn)
            return e.message;
    }
    if (role == Qt::ForegroundRole && logSeverity(e.type) >= logSeverity(QtWarningMsg) &&
        index.column() == LevelColumn) {
        return logSeverity(e.type) >= logSeverity(QtCriticalMsg) ? theme::errorText() : theme::warningText();
    }
    return {};
}

QVariant LogModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};
    switch (section) {
    case TimeColumn:
        return tr("Time");
    case LevelColumn:
        return tr("Level");
    case CategoryColumn:
        return tr("Category");
    case MessageColumn:
        return tr("Message");
    default:
        return {};
    }
}

QStringList LogModel::categories() const
{
    return m_categories;
}

void LogModel::fetchNew()
{
    LogBuffer* buffer = m_buffer.data();
    if (!buffer)
        return;
    const QList<LogEntry> added = buffer->entriesAfter(m_last);
    if (added.isEmpty())
        return;
    m_last = added.last().serial;
    bool newCategory = false;
    for (const LogEntry& e : added) {
        if (!m_categories.contains(e.category)) {
            m_categories.push_back(e.category);
            newCategory = true;
        }
    }
    beginInsertRows({}, int(m_entries.size()), int(m_entries.size() + added.size() - 1));
    m_entries += added;
    endInsertRows();
    // Drop what the buffer no longer keeps.
    const qsizetype excess = m_entries.size() - buffer->capacity();
    if (excess > 0) {
        beginRemoveRows({}, 0, int(excess - 1));
        m_entries.remove(0, excess);
        endRemoveRows();
    }
    if (newCategory) {
        std::sort(m_categories.begin(), m_categories.end());
        Q_EMIT categoriesChanged();
    }
}

void LogModel::reset()
{
    beginResetModel();
    m_entries.clear();
    if (LogBuffer* buffer = m_buffer.data())
        m_last = buffer->lastSerial();
    endResetModel();
}

// --- LogFilterModel ------------------------------------------------------------------

void LogFilterModel::setMinimumSeverity(int severity)
{
    S3FM_BEGIN_FILTER_CHANGE();
    m_minimumSeverity = severity;
    S3FM_END_FILTER_CHANGE();
}

void LogFilterModel::setCategory(const QString& category)
{
    S3FM_BEGIN_FILTER_CHANGE();
    m_category = category;
    S3FM_END_FILTER_CHANGE();
}

void LogFilterModel::setText(const QString& text)
{
    S3FM_BEGIN_FILTER_CHANGE();
    m_text = text.trimmed();
    S3FM_END_FILTER_CHANGE();
}

bool LogFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    Q_UNUSED(sourceParent)
    const auto* model = static_cast<const LogModel*>(sourceModel());
    const LogEntry& e = model->entry(sourceRow);
    if (logSeverity(e.type) < m_minimumSeverity)
        return false;
    if (!m_category.isEmpty() && e.category != m_category)
        return false;
    return m_text.isEmpty() || e.message.contains(m_text, Qt::CaseInsensitive) ||
           e.category.contains(m_text, Qt::CaseInsensitive);
}

// --- LogDock -------------------------------------------------------------------------

LogDock::LogDock(LogBuffer* buffer, QWidget* parent) : QDockWidget(tr("Log"), parent), m_buffer(buffer)
{
    setObjectName(QStringLiteral("logDock"));
    m_model = new LogModel(buffer, this);
    m_filter = new LogFilterModel(this);
    m_filter->setSourceModel(m_model);

    auto* content = new QWidget(this);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(4, 4, 4, 4);
    auto* bar = new QHBoxLayout;
    m_level = new QComboBox(content);
    m_level->setToolTip(tr("Lowest level shown"));
    m_level->setAccessibleName(m_level->toolTip());
    m_level->addItem(tr("All levels"), logSeverity(QtDebugMsg));
    m_level->addItem(tr("Info and above"), logSeverity(QtInfoMsg));
    m_level->addItem(tr("Warnings and errors"), logSeverity(QtWarningMsg));
    m_level->addItem(tr("Errors only"), logSeverity(QtCriticalMsg));
    bar->addWidget(m_level);
    m_category = new QComboBox(content);
    m_category->setToolTip(tr("Category"));
    m_category->setAccessibleName(m_category->toolTip());
    m_category->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_category->addItem(tr("All categories"), QString());
    bar->addWidget(m_category);
    m_text = new QLineEdit(content);
    m_text->setPlaceholderText(tr("Filter messages"));
    m_text->setAccessibleName(tr("Filter messages"));
    m_text->setClearButtonEnabled(true);
    bar->addWidget(m_text, 1);
    const auto button = [content, bar](const QString& text, const QString& tip) {
        auto* b = new QToolButton(content);
        b->setText(text);
        b->setToolTip(tip);
        b->setAutoRaise(true);
        bar->addWidget(b);
        return b;
    };
    QToolButton* copy = button(tr("Copy"), tr("Copy the selected messages, or all shown ones"));
    QToolButton* save = button(tr("Save…"), tr("Save the shown messages to a file"));
    QToolButton* clearButton = button(tr("Clear"), tr("Remove all messages"));
    layout->addLayout(bar);

    m_view = new QTreeView(content);
    m_view->setAccessibleName(tr("Log messages"));
    m_view->setModel(m_filter);
    m_view->setRootIsDecorated(false);
    m_view->setUniformRowHeights(true);
    m_view->setAllColumnsShowFocus(true);
    m_view->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_view->setTextElideMode(Qt::ElideRight);
    m_view->header()->setStretchLastSection(true);
    m_view->header()->setSectionResizeMode(LogModel::TimeColumn, QHeaderView::ResizeToContents);
    m_view->header()->setSectionResizeMode(LogModel::LevelColumn, QHeaderView::ResizeToContents);
    m_view->header()->setSectionResizeMode(LogModel::CategoryColumn, QHeaderView::ResizeToContents);
    layout->addWidget(m_view, 1);
    setWidget(content);

    auto* copyAction = new QAction(tr("Copy"), m_view);
    copyAction->setShortcut(QKeySequence::Copy);
    copyAction->setShortcutContext(Qt::WidgetShortcut);
    m_view->addAction(copyAction);
    connect(copyAction, &QAction::triggered, this, &LogDock::copySelection);

    connect(m_level, &QComboBox::currentIndexChanged, this,
            [this] { m_filter->setMinimumSeverity(m_level->currentData().toInt()); });
    connect(m_category, &QComboBox::currentIndexChanged, this,
            [this] { m_filter->setCategory(m_category->currentData().toString()); });
    connect(m_text, &QLineEdit::textChanged, m_filter, &LogFilterModel::setText);
    connect(copy, &QToolButton::clicked, this, &LogDock::copySelection);
    connect(save, &QToolButton::clicked, this, &LogDock::saveAs);
    connect(clearButton, &QToolButton::clicked, this, &LogDock::clear);
    connect(m_model, &LogModel::categoriesChanged, this, &LogDock::updateCategories);
    // Follow new messages while the view is scrolled to the bottom.
    connect(m_view->verticalScrollBar(), &QScrollBar::valueChanged, this,
            [this](int value) { m_follow = value >= m_view->verticalScrollBar()->maximum(); });
    connect(m_filter, &QAbstractItemModel::rowsInserted, this, &LogDock::scrollIfFollowing);
    updateCategories();
    m_level->setCurrentIndex(1); // info and above
}

void LogDock::setMinimumSeverity(int severity)
{
    const int i = m_level->findData(severity);
    if (i >= 0)
        m_level->setCurrentIndex(i);
}

void LogDock::setFilterText(const QString& text)
{
    m_text->setText(text);
}

void LogDock::setCategory(const QString& category)
{
    const int i = m_category->findData(category);
    m_category->setCurrentIndex(qMax(0, i));
}

void LogDock::updateCategories()
{
    const QString current = m_category->currentData().toString();
    QSignalBlocker block(m_category);
    while (m_category->count() > 1)
        m_category->removeItem(1);
    for (const QString& c : m_model->categories())
        m_category->addItem(c, c);
    m_category->setCurrentIndex(qMax(0, m_category->findData(current)));
}

void LogDock::scrollIfFollowing()
{
    if (m_follow)
        m_view->scrollToBottom();
}

QList<LogEntry> LogDock::visibleEntries() const
{
    QList<LogEntry> out;
    for (int r = 0; r < m_filter->rowCount(); ++r)
        out.push_back(m_model->entry(m_filter->mapToSource(m_filter->index(r, 0)).row()));
    return out;
}

QString LogDock::selectedText() const
{
    QModelIndexList rows = m_view->selectionModel()->selectedRows();
    if (rows.isEmpty())
        return formatLogEntries(visibleEntries());
    std::sort(rows.begin(), rows.end(),
              [](const QModelIndex& a, const QModelIndex& b) { return a.row() < b.row(); });
    QList<LogEntry> entries;
    for (const QModelIndex& i : std::as_const(rows))
        entries.push_back(m_model->entry(m_filter->mapToSource(i).row()));
    return formatLogEntries(entries);
}

void LogDock::copySelection()
{
    QApplication::clipboard()->setText(selectedText());
}

bool LogDock::save(const QString& path) const
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    const QByteArray bytes = (formatLogEntries(visibleEntries()) + u'\n').toUtf8();
    return file.write(bytes) == bytes.size() && file.commit();
}

void LogDock::saveAs()
{
    const QString name = QStringLiteral("s3fm-%1.log")
                             .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")));
    const QString path = QFileDialog::getSaveFileName(this, tr("Save Log"), QDir::home().filePath(name),
                                                      tr("Log files (*.log *.txt)"));
    if (path.isEmpty())
        return;
    if (!save(path))
        QMessageBox::warning(this, tr("Save Log"),
                             tr("Could not write %1").arg(QDir::toNativeSeparators(path)));
}

void LogDock::clear()
{
    m_buffer->clear();
}

} // namespace s3fm
