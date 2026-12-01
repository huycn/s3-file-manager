#include "models/SyncPlanModel.h"

#include "core/Format.h"
#include "models/IconCache.h"

#include <QGuiApplication>
#include <QPalette>

// Qt 6.10 replaced invalidateRowsFilter() with begin/endFilterChange(); support both.
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#define S3FM_BEGIN_FILTER_CHANGE() beginFilterChange()
#define S3FM_END_FILTER_CHANGE() endFilterChange(QSortFilterProxyModel::Direction::Rows)
#else
#define S3FM_BEGIN_FILTER_CHANGE() (void)0
#define S3FM_END_FILTER_CHANGE() invalidateRowsFilter()
#endif

namespace s3fm {

namespace {

// Mid tones that read on light and dark backgrounds (as in the compare column).
QColor actionColor(const SyncItem& item)
{
    switch (item.action) {
    case SyncAction::CopyToRight:
    case SyncAction::CopyToLeft:
        return {0x3a, 0xa6, 0x55};
    case SyncAction::DeleteRight:
    case SyncAction::DeleteLeft:
        return {0xd9, 0x53, 0x4f};
    case SyncAction::None:
        break;
    }
    if (item.isConflict())
        return {0xd0, 0x8a, 0x1e};
    return QGuiApplication::palette().color(QPalette::Disabled, QPalette::Text);
}

bool isUnchanged(const SyncItem& item)
{
    return item.proposed == SyncAction::None && !item.isConflict() &&
           (item.state == CompareState::Same || (item.leftIsDir() && item.rightIsDir()));
}

} // namespace

SyncPlanModel::SyncPlanModel(QObject* parent) : QAbstractTableModel(parent) {}

void SyncPlanModel::setPlan(SyncPlan plan)
{
    beginResetModel();
    m_plan = std::move(plan);
    m_hasPlan = true;
    endResetModel();
    Q_EMIT actionsChanged();
}

void SyncPlanModel::clear()
{
    beginResetModel();
    m_plan = {};
    m_hasPlan = false;
    endResetModel();
    Q_EMIT actionsChanged();
}

void SyncPlanModel::setAction(int row, SyncAction action)
{
    if (row < 0 || row >= rowCount() || !isSyncActionValid(m_plan.items[row], action))
        return;
    rowsChanged(row, int(setSyncAction(m_plan, row, action)));
}

void SyncPlanModel::resetAction(int row)
{
    if (row < 0 || row >= rowCount())
        return;
    rowsChanged(row, int(resetSyncAction(m_plan, row)));
}

void SyncPlanModel::setOptions(const SyncOptions& options)
{
    beginResetModel();
    m_plan.options.direction = options.direction;
    m_plan.options.deleteExtraneous = options.deleteExtraneous;
    proposeSyncActions(m_plan);
    endResetModel();
    Q_EMIT actionsChanged();
}

void SyncPlanModel::rowsChanged(int first, int end)
{
    Q_EMIT dataChanged(index(first, 0), index(end - 1, ColumnCount - 1));
    Q_EMIT actionsChanged();
}

SyncAction SyncPlanModel::defaultAction(const SyncItem& item) const
{
    QList<SyncAction> order;
    switch (m_plan.options.direction) {
    case SyncDirection::LeftToRight:
        order = {SyncAction::CopyToRight, SyncAction::DeleteRight};
        break;
    case SyncDirection::RightToLeft:
        order = {SyncAction::CopyToLeft, SyncAction::DeleteLeft};
        break;
    case SyncDirection::Both:
        order = item.state == CompareState::Older ? QList{SyncAction::CopyToLeft, SyncAction::CopyToRight}
                                                  : QList{SyncAction::CopyToRight, SyncAction::CopyToLeft};
        break;
    }
    for (SyncAction a : std::as_const(order)) {
        // A check box never deletes something that exists on both sides (a whole folder!);
        // that takes the context menu.
        const bool deletes = a == SyncAction::DeleteRight || a == SyncAction::DeleteLeft;
        if (deletes && item.hasLeft && item.hasRight)
            continue;
        if (isSyncActionValid(item, a))
            return a;
    }
    return SyncAction::None;
}

QString SyncPlanModel::actionText(SyncAction action)
{
    switch (action) {
    case SyncAction::None:
        return {};
    case SyncAction::CopyToRight:
        return tr("copy →", "sync action: copy from the left panel to the right one");
    case SyncAction::CopyToLeft:
        return tr("← copy", "sync action: copy from the right panel to the left one");
    case SyncAction::DeleteRight:
        return tr("delete right", "sync action: delete in the right panel");
    case SyncAction::DeleteLeft:
        return tr("delete left", "sync action: delete in the left panel");
    }
    return {};
}

int SyncPlanModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_plan.items.size());
}

int SyncPlanModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant SyncPlanModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount())
        return {};
    const SyncItem& item = m_plan.items[index.row()];
    const int column = index.column();
    switch (role) {
    case UnchangedRole:
        return isUnchanged(item);
    case ActionRole:
        return int(item.action);
    case Qt::DisplayRole:
        switch (column) {
        case PathColumn:
            return item.path;
        case LeftSizeColumn:
            return item.hasLeft && !item.leftIsDir() ? formatSize(item.left.size) : QString();
        case RightSizeColumn:
            return item.hasRight && !item.rightIsDir() ? formatSize(item.right.size) : QString();
        case LeftTimeColumn:
            return item.hasLeft && !item.leftIsDir() ? formatDateTime(item.left.modified) : QString();
        case RightTimeColumn:
            return item.hasRight && !item.rightIsDir() ? formatDateTime(item.right.modified) : QString();
        case ActionColumn:
            return actionText(item.action);
        case StateColumn:
            return item.stateText();
        default:
            return {};
        }
    case Qt::DecorationRole:
        if (column == PathColumn)
            return IconCache::instance().iconFor(item.hasLeft ? item.left : item.right);
        return {};
    case Qt::CheckStateRole:
        if (column == ActionColumn && (flags(index) & Qt::ItemIsUserCheckable))
            return item.action == SyncAction::None ? Qt::Unchecked : Qt::Checked;
        return {};
    case Qt::TextAlignmentRole:
        if (column == LeftSizeColumn || column == RightSizeColumn)
            return QVariant::fromValue(Qt::AlignRight | Qt::AlignVCenter);
        return {};
    case Qt::ForegroundRole:
        if (column == ActionColumn || column == StateColumn || isUnchanged(item))
            return actionColor(item);
        return {};
    case Qt::ToolTipRole: {
        if (column == PathColumn)
            return item.path;
        if (column != StateColumn && column != ActionColumn)
            return {};
        QStringList lines;
        if (item.isConflict())
            lines.push_back(item.state == CompareState::Conflict
                                ? tr("A file on one side and a folder on the other: choose what to keep.")
                                : tr("Both sides changed and neither is newer: choose what to keep."));
        if ((item.leftIsDir() && item.excludedLeft) || (item.rightIsDir() && item.excludedRight))
            lines.push_back(tr("This folder holds items left out by the filters, so it is never deleted "
                               "as a whole."));
        if (item.content == ContentVerdict::Unknown)
            lines.push_back(tr("The content could not be checked."));
        if (!item.note.isEmpty())
            lines.push_back(item.note);
        return lines.isEmpty() ? QVariant() : QVariant(lines.join(u'\n'));
    }
    default:
        return {};
    }
}

bool SyncPlanModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || index.column() != ActionColumn || role != Qt::CheckStateRole)
        return false;
    const int row = index.row();
    const SyncItem& item = m_plan.items[row];
    if (value.value<Qt::CheckState>() == Qt::Unchecked) {
        setAction(row, SyncAction::None);
    } else if (item.proposed != SyncAction::None) {
        resetAction(row);
    } else {
        setAction(row, defaultAction(item));
    }
    return true;
}

Qt::ItemFlags SyncPlanModel::flags(const QModelIndex& index) const
{
    Qt::ItemFlags f = QAbstractTableModel::flags(index);
    if (index.isValid() && index.column() == ActionColumn) {
        const SyncItem& item = m_plan.items[index.row()];
        if (item.action != SyncAction::None || defaultAction(item) != SyncAction::None)
            f |= Qt::ItemIsUserCheckable;
    }
    return f;
}

QVariant SyncPlanModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};
    switch (section) {
    case PathColumn:
        return tr("Name");
    case LeftSizeColumn:
        return tr("Left Size");
    case LeftTimeColumn:
        return tr("Left Modified");
    case ActionColumn:
        return tr("Action");
    case RightTimeColumn:
        return tr("Right Modified");
    case RightSizeColumn:
        return tr("Right Size");
    case StateColumn:
        return tr("Comparison");
    default:
        return {};
    }
}

void SyncPlanFilter::setShowUnchanged(bool show)
{
    if (m_showUnchanged == show)
        return;
    S3FM_BEGIN_FILTER_CHANGE();
    m_showUnchanged = show;
    S3FM_END_FILTER_CHANGE();
}

bool SyncPlanFilter::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    if (m_showUnchanged)
        return true;
    return !sourceModel()->index(sourceRow, 0, sourceParent).data(SyncPlanModel::UnchangedRole).toBool();
}

} // namespace s3fm
