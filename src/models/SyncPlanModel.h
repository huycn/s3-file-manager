#pragma once

#include "transfer/Sync.h"

#include <QAbstractTableModel>
#include <QSortFilterProxyModel>

namespace s3fm {

// Rows of a SyncPlan for the Synchronize Folders preview, in plan order (folders before their
// contents). The action column is checkable: unchecking skips an item, checking brings back
// its proposed action. Changing a folder changes its contents too (setSyncAction()).
class SyncPlanModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column
    {
        PathColumn,
        LeftSizeColumn,
        LeftTimeColumn,
        ActionColumn,
        RightTimeColumn,
        RightSizeColumn,
        StateColumn,
        ColumnCount
    };
    enum Role
    {
        // True for rows with nothing to look at: identical files and folders on both sides
        // that are left alone (hidden unless "show identical" is on).
        UnchangedRole = Qt::UserRole + 1,
        ActionRole, // int(SyncAction)
    };

    explicit SyncPlanModel(QObject* parent = nullptr);

    void setPlan(SyncPlan plan);
    void clear();
    const SyncPlan& plan() const { return m_plan; }
    bool hasPlan() const { return m_hasPlan; }

    // Changes the action of `row` and its contents (if valid for the row).
    void setAction(int row, SyncAction action);
    void resetAction(int row);
    // Proposes actions again for new options (direction, delete); manual changes are lost.
    void setOptions(const SyncOptions& options);

    // Short label for an action ("copy →", …), translated.
    static QString actionText(SyncAction action);

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

Q_SIGNALS:
    void actionsChanged();

private:
    void rowsChanged(int first, int end);
    // Action to use when a skipped row is checked again.
    SyncAction defaultAction(const SyncItem& item) const;

    SyncPlan m_plan;
    bool m_hasPlan = false;
};

// Hides unchanged rows unless showUnchanged is set.
class SyncPlanFilter : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    void setShowUnchanged(bool show);
    bool showUnchanged() const { return m_showUnchanged; }

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    bool m_showUnchanged = false;
};

} // namespace s3fm
