#pragma once

#include "core/Error.h"
#include "core/Location.h"
#include "transfer/Sync.h"

#include <QDialog>

#include <memory>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QSettings;
class QSpinBox;
class QTreeView;

namespace s3fm {

class OperationContext;
class ProviderRegistry;
class SyncPlanFilter;
class SyncPlanModel;

// Synchronize Folders (File menu): options, a dry-run comparison of the two folders whose
// actions can be changed row by row, and "Synchronize", which accepts the dialog. The caller
// then queues syncRequests(plan()). Nothing is changed before that.
class SyncDialog : public QDialog
{
    Q_OBJECT

public:
    SyncDialog(ProviderRegistry* registry, const Location& left, const Location& right,
               const SyncOptions& options, QWidget* parent = nullptr);
    ~SyncDialog() override;

    SyncOptions options() const;
    // The compared plan with the actions chosen (valid after a comparison).
    const SyncPlan& plan() const;
    bool hasPlan() const;
    bool isComparing() const { return m_ctx != nullptr; }
    SyncPlanModel* model() const { return m_model; }

    // Starts the comparison (as the Compare button does).
    void compare();
    // Sets the action of the selected rows (as the context menu does).
    void setSelectedAction(SyncAction action);
    void resetSelectedActions();

    // Options last used (QSettings group "sync"); case sensitivity is not stored.
    static SyncOptions load(QSettings& settings);
    static void save(QSettings& settings, const SyncOptions& options);

    void accept() override;
    void done(int result) override;

Q_SIGNALS:
    void compareFinished(); // a comparison ended (also on failure or cancel)

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void stopCompare();
    void onPlanned(const Result<SyncPlan>& result);
    void showProgress(qint64 done, qint64 total);
    void directionChanged();
    void compareOptionsChanged();
    void updateState();
    void showContextMenu(const QPoint& pos);
    QList<int> selectedRows() const;
    void toggleSelected();

    ProviderRegistry* m_registry;
    Location m_left;
    Location m_right;
    SyncOptions m_base;
    bool m_stale = false; // options changed since the comparison

    QComboBox* m_direction;
    QCheckBox* m_mirror;
    QCheckBox* m_time;
    QSpinBox* m_tolerance;
    QCheckBox* m_content;
    QLineEdit* m_include;
    QLineEdit* m_exclude;
    QPushButton* m_compareButton;
    QLabel* m_status;
    QProgressBar* m_progress;
    QTreeView* m_view;
    QCheckBox* m_showUnchanged;
    QLabel* m_summary;
    QPushButton* m_syncButton;
    SyncPlanModel* m_model;
    SyncPlanFilter* m_filter;
    std::shared_ptr<OperationContext> m_ctx; // running comparison
};

} // namespace s3fm
