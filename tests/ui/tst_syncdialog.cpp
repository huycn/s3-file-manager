// Synchronize Folders (task 10.3): the dialog's dry run, editing actions in the preview,
// option changes, settings, and the main window action that queues the jobs.

#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "models/SyncPlanModel.h"
#include "providers/local/LocalProvider.h"
#include "transfer/TransferJob.h"
#include "transfer/TransferQueue.h"
#include "ui/dialogs/SyncDialog.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/panel/PanelWidget.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QTreeView>

using namespace s3fm;

namespace {

const QDateTime kT0 = QDateTime(QDate(2026, 1, 1), QTime(12, 0), QTimeZone::UTC);

void write(const QString& path, const QByteArray& data, int secs = 0)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
    f.flush(); // or closing would set the time again
    QVERIFY(f.setFileTime(kT0.addSecs(secs), QFileDevice::FileModificationTime));
}

QByteArray read(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

bool compare(SyncDialog& dialog)
{
    QSignalSpy done(&dialog, &SyncDialog::compareFinished);
    dialog.compare();
    return done.wait(10000) || done.count() == 1;
}

// Visible rows: "path action" (action column text, or "-").
QStringList rows(const SyncDialog& dialog)
{
    auto* view = dialog.findChild<QTreeView*>(QStringLiteral("plan"));
    QStringList out;
    for (int r = 0; r < view->model()->rowCount(); ++r) {
        const QString action = view->model()->index(r, SyncPlanModel::ActionColumn).data().toString();
        out.push_back(view->model()->index(r, SyncPlanModel::PathColumn).data().toString() + u' ' +
                      (action.isEmpty() ? QStringLiteral("-") : action));
    }
    return out;
}

int visibleRow(const SyncDialog& dialog, const QString& path)
{
    auto* view = dialog.findChild<QTreeView*>(QStringLiteral("plan"));
    for (int r = 0; r < view->model()->rowCount(); ++r) {
        if (view->model()->index(r, SyncPlanModel::PathColumn).data().toString() == path)
            return r;
    }
    return -1;
}

void selectVisible(SyncDialog& dialog, const QString& path)
{
    auto* view = dialog.findChild<QTreeView*>(QStringLiteral("plan"));
    const int r = visibleRow(dialog, path);
    QVERIFY(r >= 0);
    view->setCurrentIndex(view->model()->index(r, 0));
}

bool waitIdle(PanelWidget& panel)
{
    return QTest::qWaitFor([&] { return !panel.model()->isLoading(); }, 10000);
}

} // namespace

class TestSyncDialog : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    ProviderRegistry m_registry;

    QString left() const { return m_tmp.filePath(QStringLiteral("left")); }
    QString right() const { return m_tmp.filePath(QStringLiteral("right")); }
    Location leftLoc() const { return Location::local(left()); }
    Location rightLoc() const { return Location::local(right()); }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("s3fm-tests"));
        QCoreApplication::setApplicationName(QStringLiteral("tst_syncdialog"));
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        qRegisterMetaType<s3fm::TransferJob*>();
    }

    void init()
    {
        QSettings().clear();
        QDir(left()).removeRecursively();
        QDir(right()).removeRecursively();
        write(left() + QStringLiteral("/same.txt"), "same");
        write(right() + QStringLiteral("/same.txt"), "same");
        write(left() + QStringLiteral("/changed.txt"), "new!", 1000);
        write(right() + QStringLiteral("/changed.txt"), "old.");
        write(left() + QStringLiteral("/only-left.txt"), "l");
        write(right() + QStringLiteral("/only-right.txt"), "r");
        write(left() + QStringLiteral("/sub/z"), "z");
        write(left() + QStringLiteral("/both/x"), "x");
        write(right() + QStringLiteral("/both/x"), "x");
    }

    void dryRunAndOptions()
    {
        SyncDialog dialog(&m_registry, leftLoc(), rightLoc(), {});
        auto* syncButton = dialog.findChild<QPushButton*>(QStringLiteral("syncButton"));
        auto* summary = dialog.findChild<QLabel*>(QStringLiteral("summary"));
        QVERIFY(!dialog.hasPlan());
        QVERIFY(!syncButton->isEnabled());

        QVERIFY(compare(dialog));
        QVERIFY(dialog.hasPlan());
        // Unchanged rows (identical files, folders on both sides) are hidden by default.
        QCOMPARE(rows(dialog),
                 (QStringList{QStringLiteral("changed.txt copy →"), QStringLiteral("only-left.txt copy →"),
                              QStringLiteral("only-right.txt -"), QStringLiteral("sub copy →"),
                              QStringLiteral("sub/z copy →")}));
        QVERIFY(syncButton->isEnabled());
        QVERIFY2(summary->text().startsWith(QStringLiteral("3 file")), qPrintable(summary->text()));
        QVERIFY(
            dialog.findChild<QLabel*>(QStringLiteral("status"))->text().contains(QStringLiteral("8 item")));

        dialog.findChild<QCheckBox*>(QStringLiteral("showUnchanged"))->setChecked(true);
        QCOMPARE(rows(dialog).size(), 8);
        QVERIFY(rows(dialog).contains(QStringLiteral("same.txt -")));

        // Direction and mirror change the actions without a new scan.
        auto* direction = dialog.findChild<QComboBox*>(QStringLiteral("direction"));
        auto* mirror = dialog.findChild<QCheckBox*>(QStringLiteral("mirror"));
        mirror->setChecked(true);
        QVERIFY(rows(dialog).contains(QStringLiteral("only-right.txt delete right")));
        direction->setCurrentIndex(direction->findData(int(SyncDirection::Both)));
        QVERIFY(!mirror->isEnabled());
        QVERIFY(rows(dialog).contains(QStringLiteral("only-right.txt ← copy")));
        QVERIFY(rows(dialog).contains(QStringLiteral("changed.txt copy →")));
        direction->setCurrentIndex(direction->findData(int(SyncDirection::RightToLeft)));
        QVERIFY(mirror->isEnabled());
        QVERIFY(rows(dialog).contains(QStringLiteral("only-left.txt delete left")));
        QVERIFY(rows(dialog).contains(QStringLiteral("sub delete left")));
        QCOMPARE(dialog.options().direction, SyncDirection::RightToLeft);
        QVERIFY(dialog.options().deleteExtraneous);

        // Comparison options need a new scan.
        dialog.findChild<QLineEdit*>(QStringLiteral("exclude"))->setText(QStringLiteral("*.tmp; sub"));
        QVERIFY(!syncButton->isEnabled());
        QVERIFY(summary->text().contains(QStringLiteral("compare again")));
        QCOMPARE(dialog.options().exclude, (QStringList{QStringLiteral("*.tmp"), QStringLiteral("sub")}));
        QVERIFY(compare(dialog));
        QVERIFY(syncButton->isEnabled());
        QCOMPARE(visibleRow(dialog, QStringLiteral("sub")), -1);
    }

    void editRows()
    {
        SyncDialog dialog(&m_registry, leftLoc(), rightLoc(), {});
        dialog.show();
        QVERIFY(compare(dialog));
        auto* view = dialog.findChild<QTreeView*>(QStringLiteral("plan"));

        // Space skips the selected row; a folder takes its contents along.
        selectVisible(dialog, QStringLiteral("sub"));
        QTest::keyClick(view, Qt::Key_Space);
        QVERIFY(rows(dialog).contains(QStringLiteral("sub -")));
        QVERIFY(rows(dialog).contains(QStringLiteral("sub/z -")));
        QTest::keyClick(view, Qt::Key_Space);
        QVERIFY(rows(dialog).contains(QStringLiteral("sub/z copy →")));

        // The check box in the action column does the same.
        const QModelIndex check = view->model()->index(visibleRow(dialog, QStringLiteral("changed.txt")),
                                                       SyncPlanModel::ActionColumn);
        QCOMPARE(check.data(Qt::CheckStateRole).value<Qt::CheckState>(), Qt::Checked);
        QVERIFY(view->model()->setData(check, Qt::Unchecked, Qt::CheckStateRole));
        QVERIFY(rows(dialog).contains(QStringLiteral("changed.txt -")));

        // A kept extra file can be checked: in a one-way sync to the right that deletes it.
        const QModelIndex extra = view->model()->index(visibleRow(dialog, QStringLiteral("only-right.txt")),
                                                       SyncPlanModel::ActionColumn);
        QVERIFY(view->model()->flags(extra) & Qt::ItemIsUserCheckable);
        QVERIFY(view->model()->setData(extra, Qt::Checked, Qt::CheckStateRole));
        QVERIFY(rows(dialog).contains(QStringLiteral("only-right.txt delete right")));

        // A folder on both sides has no check box (it would delete the whole folder).
        dialog.findChild<QCheckBox*>(QStringLiteral("showUnchanged"))->setChecked(true);
        const QModelIndex both =
            view->model()->index(visibleRow(dialog, QStringLiteral("both")), SyncPlanModel::ActionColumn);
        QVERIFY(!(view->model()->flags(both) & Qt::ItemIsUserCheckable));
        QVERIFY(!both.data(Qt::CheckStateRole).isValid());
        dialog.findChild<QCheckBox*>(QStringLiteral("showUnchanged"))->setChecked(false);

        // Context-menu actions on the selection; invalid ones are left out.
        selectVisible(dialog, QStringLiteral("only-right.txt"));
        dialog.setSelectedAction(SyncAction::CopyToLeft);
        QVERIFY(rows(dialog).contains(QStringLiteral("only-right.txt ← copy")));
        dialog.setSelectedAction(SyncAction::CopyToRight); // not possible: nothing on the left
        QVERIFY(rows(dialog).contains(QStringLiteral("only-right.txt ← copy")));
        dialog.resetSelectedActions();
        QVERIFY(rows(dialog).contains(QStringLiteral("only-right.txt -")));

        const SyncSummary s = summarizeSync(dialog.plan());
        QCOMPARE(s.copyRightFiles, 2); // only-left.txt, sub/z
        QCOMPARE(s.createRightDirs, 1);
        QCOMPARE(s.deleteRight, 0);
    }

    void cancelComparison()
    {
        SyncDialog dialog(&m_registry, leftLoc(), rightLoc(), {});
        QSignalSpy done(&dialog, &SyncDialog::compareFinished);
        dialog.compare();
        QVERIFY(dialog.isComparing());
        dialog.findChild<QPushButton*>(QStringLiteral("compareButton"))->click(); // "Stop"
        QVERIFY(done.wait(10000) || done.count() == 1);
        QVERIFY(!dialog.isComparing());
        // Either it was quick enough to finish, or it says it was cancelled.
        const QString status = dialog.findChild<QLabel*>(QStringLiteral("status"))->text();
        QVERIFY2(dialog.hasPlan() || status.contains(QStringLiteral("cancelled")), qPrintable(status));
    }

    void settingsRoundTrip()
    {
        QSettings settings(m_tmp.filePath(QStringLiteral("s.ini")), QSettings::IniFormat);
        QCOMPARE(SyncDialog::load(settings), SyncOptions{});
        SyncOptions o;
        o.direction = SyncDirection::Both;
        o.deleteExtraneous = true;
        o.compare.compareTime = false;
        o.compare.timeToleranceSecs = 9;
        o.compare.compareContent = false;
        o.include = {QStringLiteral("*.txt")};
        o.exclude = {QStringLiteral(".git"), QStringLiteral("*.tmp")};
        SyncDialog::save(settings, o);
        QCOMPARE(SyncDialog::load(settings), o);

        SyncDialog dialog(&m_registry, leftLoc(), rightLoc(), o);
        QCOMPARE(dialog.options(), o);
        QVERIFY(!dialog.findChild<QCheckBox*>(QStringLiteral("mirror"))->isEnabled());
    }

    void mainWindowRefusals()
    {
        MainWindow window(&m_registry);
        QAction* a = window.action(QStringLiteral("synchronize"));
        QVERIFY(a);
        QCOMPARE(a->shortcut(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
        bool inFileMenu = false;
        for (QAction* m : window.menuBar()->actions()) {
            if (m->menu() && m->menu()->actions().contains(a))
                inFileMenu = m->text() == QStringLiteral("&File");
        }
        QVERIFY(inFileMenu);

        PanelWidget& l = *window.leftPanel();
        PanelWidget& r = *window.rightPanel();
        auto show = [](PanelWidget& panel, const Location& location) {
            panel.setLocation(location);
            return waitIdle(panel) && panel.location() == location;
        };
        QVERIFY(show(l, leftLoc()));
        QVERIFY(show(r, leftLoc()));
        QVERIFY2(window.syncRefusal().contains(QStringLiteral("same folder")),
                 qPrintable(window.syncRefusal()));
        QVERIFY(show(r, Location::local(left() + QStringLiteral("/sub"))));
        QVERIFY(window.syncRefusal().contains(QStringLiteral("inside")));
        QVERIFY(show(r, rightLoc()));
        QVERIFY(window.syncRefusal().isEmpty());
    }

    void mainWindowRunsSync()
    {
        MainWindow window(&m_registry);
        PanelWidget& l = *window.leftPanel();
        PanelWidget& r = *window.rightPanel();
        l.setLocation(leftLoc());
        r.setLocation(rightLoc());
        QVERIFY(waitIdle(l));
        QVERIFY(waitIdle(r));

        // Mirror left to right through the dialog: compare, then Synchronize (and confirm the deletion).
        QSettings settings;
        SyncOptions o;
        o.deleteExtraneous = true;
        SyncDialog::save(settings, o);
        bool sawDialog = false;
        QTimer::singleShot(0, this, [&] {
            auto* dialog = qobject_cast<SyncDialog*>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            sawDialog = true;
            connect(dialog, &SyncDialog::compareFinished, dialog, [dialog] {
                QTimer::singleShot(0, dialog, [] {
                    auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                    if (box)
                        box->button(QMessageBox::Yes)->click();
                });
                dialog->accept();
            });
            dialog->compare();
        });
        QSignalSpy finished(&window, &MainWindow::transferFinished);
        window.action(QStringLiteral("synchronize"))->trigger();
        QVERIFY(sawDialog);
        QVERIFY(finished.wait(10000) || finished.count() == 1);
        auto* job = finished.first().first().value<TransferJob*>();
        QCOMPARE(job->kind(), TransferKind::Sync);
        QCOMPARE(job->state(), JobState::Done);
        QCOMPARE(read(right() + QStringLiteral("/changed.txt")), QByteArray("new!"));
        QCOMPARE(read(right() + QStringLiteral("/sub/z")), QByteArray("z"));
        QCOMPARE(read(right() + QStringLiteral("/only-left.txt")), QByteArray("l"));
        QVERIFY(!QFileInfo::exists(right() + QStringLiteral("/only-right.txt")));

        // queueSync() with a two-way plan queues one job per direction.
        write(left() + QStringLiteral("/a.txt"), "a");
        write(right() + QStringLiteral("/b.txt"), "b");
        SyncOptions both;
        both.direction = SyncDirection::Both;
        LocalProvider local;
        OperationContext ctx;
        auto plan = planSync(local, leftLoc(), local, rightLoc(), both, {}, ctx);
        QVERIFY(plan);
        const QList<TransferJob*> jobs = window.queueSync(plan.value());
        QCOMPARE(jobs.size(), 2);
        QVERIFY(QTest::qWaitFor([&] { return jobs[0]->isFinished() && jobs[1]->isFinished(); }, 10000));
        QCOMPARE(read(right() + QStringLiteral("/a.txt")), QByteArray("a"));
        QCOMPARE(read(left() + QStringLiteral("/b.txt")), QByteArray("b"));
    }
};

QTEST_MAIN(TestSyncDialog)
#include "tst_syncdialog.moc"
