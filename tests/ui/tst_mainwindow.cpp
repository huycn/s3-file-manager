#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "models/EntrySortProxy.h"
#include "providers/local/LocalProvider.h"
#include "transfer/TransferJob.h"
#include "transfer/TransferQueue.h"
#include "ui/RowDelegate.h"
#include "ui/docks/TransferDock.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/panel/PanelView.h"
#include "ui/panel/PanelWidget.h"

#include <QAction>
#include <QApplication>
#include <QEnterEvent>
#include <QStyleOptionFrame>
#include <QDir>
#include <QFile>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLayout>
#include <QMenuBar>
#include <QPushButton>
#include <QScopeGuard>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>
#include <QToolBar>
#include <QTreeView>

using namespace s3fm;

class TestMainWindow : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    ProviderRegistry m_registry;

    static bool waitIdle(PanelWidget* panel)
    {
        return QTest::qWaitFor([&] { return !panel->model()->isLoading(); }, 5000);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("s3fm-tests"));
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        QDir().mkpath(m_tmp.path() + QStringLiteral("/left/folder"));
        QDir().mkpath(m_tmp.path() + QStringLiteral("/right"));
        QFile f(m_tmp.path() + QStringLiteral("/left/file.txt"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("payload");
    }

    void opensAndCloses()
    {
        MainWindow window(&m_registry);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.leftPanel() && window.rightPanel());
        QCOMPARE(window.activePanel(), window.leftPanel());
        QVERIFY(window.action(QStringLiteral("copy")));
        QCOMPARE(window.action(QStringLiteral("copy"))->shortcut(), QKeySequence(Qt::Key_F5));
        // Rows keep some padding also in styles without any of their own (Fusion here).
        PanelView* view = window.leftPanel()->view();
        QTRY_VERIFY(view->model()->rowCount() > 0);
        QVERIFY(view->sizeHintForRow(0) >= view->fontMetrics().height() + 6);
        QVERIFY(dynamic_cast<RowDelegate*>(window.transferDock()->view()->itemDelegate()));
        QVERIFY(window.close());
    }

    void functionKeyBarHiddenByDefault()
    {
        QSettings().remove(QStringLiteral("view/functionKeyBar"));
        {
            MainWindow window(&m_registry);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            auto* bar = window.findChild<QWidget*>(QStringLiteral("functionKeyBar"));
            QVERIFY(bar);
            QVERIFY(!bar->isVisible());
            QAction* toggle = window.action(QStringLiteral("showFunctionKeyBar"));
            QVERIFY(toggle && toggle->isCheckable() && !toggle->isChecked());
            const auto bottomMargin = [&] {
                return window.centralWidget()->layout()->contentsMargins().bottom();
            };
            QCOMPARE(bottomMargin(), 2); // a small gap stands in for the hidden bar
            toggle->trigger();
            QVERIFY(bar->isVisible());
            QCOMPARE(bottomMargin(), 0);
            QVERIFY(window.close());
        }
        {
            MainWindow window(&m_registry); // the choice is remembered
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QVERIFY(window.findChild<QWidget*>(QStringLiteral("functionKeyBar"))->isVisible());
            QVERIFY(window.action(QStringLiteral("showFunctionKeyBar"))->isChecked());
            window.action(QStringLiteral("showFunctionKeyBar"))->trigger();
            QVERIFY(!window.findChild<QWidget*>(QStringLiteral("functionKeyBar"))->isVisible());
            QVERIFY(window.close());
        }
        QSettings().remove(QStringLiteral("view/functionKeyBar"));
    }

    void tabSwitchesActivePanel()
    {
        MainWindow window(&m_registry);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTest::keyClick(window.leftPanel()->view(), Qt::Key_Tab);
        QCOMPARE(window.activePanel(), window.rightPanel());
        QVERIFY(window.rightPanel()->isActive());
        QVERIFY(!window.leftPanel()->isActive());
        QTest::keyClick(window.rightPanel()->view(), Qt::Key_Tab);
        QCOMPARE(window.activePanel(), window.leftPanel());
    }

    // Left/Right activate the panel on that side; on its own side the key does nothing.
    void leftRightActivateSides()
    {
        MainWindow window(&m_registry);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        PanelWidget* left = window.leftPanel();
        PanelWidget* right = window.rightPanel();
        left->setLocation(Location::local(m_tmp.path() + QStringLiteral("/left")));
        QVERIFY(waitIdle(left));
        window.setActivePanel(left);
        left->focusView();
        QTest::keyClick(left->view(), Qt::Key_Down);
        const QModelIndex current = left->view()->currentIndex();
        const auto names = [](const EntryList& entries) {
            QStringList out;
            for (const Entry& e : entries)
                out.push_back(e.name);
            return out;
        };
        const QStringList selected = names(left->selectedEntries());
        QVERIFY(!selected.isEmpty());

        QTest::keyClick(left->view(), Qt::Key_Left); // already the left panel
        QCOMPARE(window.activePanel(), left);
        QCOMPARE(left->view()->currentIndex(), current);
        QCOMPARE(names(left->selectedEntries()), selected);

        QTest::keyClick(left->view(), Qt::Key_Right);
        QCOMPARE(window.activePanel(), right);
        QVERIFY(right->view()->hasFocus());
        QCOMPARE(names(left->selectedEntries()), selected); // the left side keeps its selection

        QTest::keyClick(right->view(), Qt::Key_Right); // stays
        QCOMPARE(window.activePanel(), right);
        QTest::keyClick(right->view(), Qt::Key_Left);
        QCOMPARE(window.activePanel(), left);
        QVERIFY(left->view()->hasFocus());
    }

    void mouseBackForwardButtons()
    {
        MainWindow window(&m_registry);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        PanelWidget* right = window.rightPanel();
        const Location parent = Location::local(m_tmp.path() + QStringLiteral("/left"));
        const Location child = Location::local(m_tmp.path() + QStringLiteral("/left/folder"));
        right->setLocation(parent);
        QVERIFY(waitIdle(right));
        right->setLocation(child);
        QVERIFY(waitIdle(right));
        QCOMPARE(window.activePanel(), window.leftPanel());

        // Acts on the panel under the cursor, which becomes active.
        QTest::mouseClick(right->view()->viewport(), Qt::BackButton);
        QVERIFY(waitIdle(right));
        QCOMPARE(right->location(), parent);
        QCOMPARE(window.activePanel(), right);

        QTest::mouseClick(right->view()->viewport(), Qt::ForwardButton);
        QVERIFY(waitIdle(right));
        QCOMPARE(right->location(), child);
    }

    // Menu entries and the F-key bar are enabled for what the active panel's location, current row
    // and selection allow.
    void actionsFollowSelection()
    {
        MainWindow window(&m_registry);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        PanelWidget* left = window.leftPanel();
        PanelWidget* right = window.rightPanel();
        left->setLocation(Location::local(m_tmp.path() + QStringLiteral("/left")));
        right->setLocation(Location::local(m_tmp.path() + QStringLiteral("/right")));
        QVERIFY(waitIdle(left));
        QVERIFY(waitIdle(right));
        window.setActivePanel(left);
        const auto enabled = [&](const char* name) { return window.action(QLatin1String(name))->isEnabled(); };
        const auto setCurrent = [&](const QString& name) {
            const int row = name.isEmpty() ? 0 : left->model()->rowForName(name); // "" = ".."
            QVERIFY(row >= 0);
            // The cursor only: the selection stays.
            left->view()->selectionModel()->setCurrentIndex(
                left->proxy()->mapFromSource(left->model()->index(row, 0)), QItemSelectionModel::NoUpdate);
        };
        const auto keyButton = [&](const QString& key) -> QPushButton* {
            const auto buttons = window.findChild<QWidget*>(QStringLiteral("functionKeyBar"))->findChildren<QPushButton*>();
            for (QPushButton* b : buttons) {
                if (b->text().startsWith(key + u' '))
                    return b;
            }
            return nullptr;
        };
        QVERIFY(keyButton(QStringLiteral("F3")) && keyButton(QStringLiteral("F8")));

        // "..": nothing to act on, but the folder itself has properties and takes new folders.
        setCurrent({});
        for (const char* name : {"view", "edit", "copy", "move", "rename", "delete", "copyS3Uri"})
            QVERIFY2(!enabled(name), name);
        for (const char* name : {"properties", "mkdir", "copyLocation", "refresh"})
            QVERIFY2(enabled(name), name);
        QVERIFY(!keyButton(QStringLiteral("F3"))->isEnabled());
        QVERIFY(!keyButton(QStringLiteral("F8"))->isEnabled());
        QVERIFY(keyButton(QStringLiteral("F7"))->isEnabled());

        // A local file: file operations, but nothing S3.
        setCurrent(QStringLiteral("file.txt"));
        for (const char* name : {"view", "edit", "copy", "move", "rename", "delete"})
            QVERIFY2(enabled(name), name);
        for (const char* name : {"copyS3Uri", "shareLink", "versionHistory", "editObjects", "restoreArchive",
                                 "showVersions", "browseAsOf", "newBucket", "bucketProperties"})
            QVERIFY2(!enabled(name), name);
        QVERIFY(keyButton(QStringLiteral("F3"))->isEnabled());
        QVERIFY(keyButton(QStringLiteral("F8"))->isEnabled());

        // A folder opens with View but cannot be edited.
        setCurrent(QStringLiteral("folder"));
        QVERIFY(enabled("view"));
        QVERIFY(!enabled("edit"));

        // The selection counts even when the cursor is back on "..".
        left->selectAll();
        setCurrent({});
        QVERIFY(enabled("copy"));
        QVERIFY(enabled("delete"));
        QVERIFY(!enabled("view"));
        left->deselectAll();
        QVERIFY(!enabled("copy"));

        // History of the active panel.
        window.setActivePanel(right);
        right->setLocation(Location::local(m_tmp.path()));
        QVERIFY(waitIdle(right));
        right->setLocation(Location::local(m_tmp.path() + QStringLiteral("/right")));
        QVERIFY(waitIdle(right));
        QVERIFY(enabled("back"));
        QVERIFY(!enabled("forward"));
        while (right->canGoBack()) {
            right->goBack();
            QVERIFY(waitIdle(right));
        }
        QVERIFY(!enabled("back"));
        QVERIFY(enabled("forward"));
        while (right->canGoForward()) {
            right->goForward();
            QVERIFY(waitIdle(right));
        }
        window.setActivePanel(left);

        // Tabs, and why Synchronize is unavailable.
        QVERIFY(!enabled("containingFolder")); // only in search results
        QVERIFY(!enabled("closeTab"));
        QVERIFY(enabled("synchronize"));
        right->setLocation(Location::local(m_tmp.path() + QStringLiteral("/left/folder")));
        QVERIFY(waitIdle(right));
        QVERIFY(!enabled("synchronize"));
        QVERIFY(!window.action(QStringLiteral("synchronize"))->statusTip().isEmpty());
    }

    // A click on empty space leaves nothing to act on: no selection and no row under the cursor.
    void emptyClickClearsTargets()
    {
        MainWindow window(&m_registry);
        window.resize(900, 600);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        PanelWidget* left = window.leftPanel();
        left->setLocation(Location::local(m_tmp.path() + QStringLiteral("/left")));
        QVERIFY(waitIdle(left));
        PanelView* view = left->view();
        const QModelIndex file =
            left->proxy()->mapFromSource(left->model()->index(left->model()->rowForName(QStringLiteral("file.txt")), 0));
        QTest::mouseClick(view->viewport(), Qt::LeftButton, {}, view->visualRect(file).center());
        QCOMPARE(left->currentEntry()->name, QStringLiteral("file.txt"));
        QVERIFY(window.action(QStringLiteral("copy"))->isEnabled());

        const QPoint empty(view->viewport()->width() / 2, view->viewport()->height() - 5);
        QVERIFY(!view->indexAt(empty).isValid());
        QTest::mouseClick(view->viewport(), Qt::LeftButton, {}, empty);
        QVERIFY(!left->currentEntry());
        QVERIFY(!left->hasTargets());
        QVERIFY(!window.action(QStringLiteral("copy"))->isEnabled());
        QVERIFY(!window.action(QStringLiteral("delete"))->isEnabled());
        QVERIFY(window.action(QStringLiteral("properties"))->isEnabled()); // of the folder

        // The keyboard brings a cursor back.
        QTest::keyClick(view, Qt::Key_Down);
        QVERIFY(view->currentIndex().isValid());
    }

    // Only the active panel (the one actions act on) is highlighted: the mouse passing over a
    // panel highlights the row under it but not the panel, and the highlight stays while the
    // focus is elsewhere. Breeze shows these as a focus frame and a hover frame.
    void onlyTheActivePanelIsHighlighted()
    {
        MainWindow window(&m_registry);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        PanelView* left = window.leftPanel()->view();
        PanelView* right = window.rightPanel()->view();
        const auto frameState = [](const PanelView* view) {
            struct Probe : PanelView
            {
                static QStyle::State state(const PanelView* v)
                {
                    QStyleOptionFrame option;
                    static_cast<const Probe*>(v)->initStyleOption(&option);
                    return option.state;
                }
            };
            return Probe::state(view);
        };
        window.setActivePanel(window.leftPanel());
        QVERIFY(frameState(left).testFlag(QStyle::State_HasFocus));
        QVERIFY(!frameState(right).testFlag(QStyle::State_HasFocus));

        QTest::mouseMove(right->viewport(), QPoint(20, 20));
        QEnterEvent enter(QPointF(20, 20), QPointF(20, 20), QPointF(20, 20));
        QApplication::sendEvent(right, &enter);
        QVERIFY(!frameState(right).testFlag(QStyle::State_MouseOver));
        QVERIFY(!frameState(right).testFlag(QStyle::State_HasFocus));
        // The rows do react to the mouse, as in any list of the style.
        QTreeView plain;
        plain.ensurePolished();
        plain.viewport()->ensurePolished();
        QCOMPARE(right->viewport()->testAttribute(Qt::WA_Hover), plain.viewport()->testAttribute(Qt::WA_Hover));

        window.setActivePanel(window.rightPanel());
        QVERIFY(frameState(right).testFlag(QStyle::State_HasFocus));
        QVERIFY(!frameState(left).testFlag(QStyle::State_HasFocus));
        right->clearFocus(); // e.g. typing in the address bar: still the panel actions act on
        QVERIFY(!right->hasFocus());
        QVERIFY(frameState(right).testFlag(QStyle::State_HasFocus));
    }

    // ".." cannot be selected, so the active panel outlines it while it is the current row (Enter
    // opens the parent). Other rows show the selection instead.
    void parentRowOutlinedWhenCurrent()
    {
        MainWindow window(&m_registry);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        PanelWidget* right = window.rightPanel();
        right->setLocation(Location::local(m_tmp.path() + QStringLiteral("/left")));
        QVERIFY(waitIdle(right));
        PanelView* view = right->view();
        const auto rowImage = [&](int row) {
            const QModelIndex index = view->model()->index(row, 0);
            QRect rect = view->visualRect(index);
            rect.setLeft(0);
            rect.setRight(view->viewport()->width() - 1);
            return view->viewport()->grab(rect).toImage();
        };
        const auto setCurrent = [&](int row) {
            view->selectionModel()->setCurrentIndex(view->model()->index(row, 0), QItemSelectionModel::NoUpdate);
        };
        QVERIFY(view->model()->index(0, 0).data(EntryListModel::IsParentRole).toBool());

        setCurrent(0);
        window.setActivePanel(window.leftPanel());
        const QImage inactive = rowImage(0);
        window.setActivePanel(right);
        QVERIFY(rowImage(0) != inactive); // outlined

        setCurrent(1); // a normal row: no outline, and ".." loses it
        QCOMPARE(rowImage(0), inactive);
        const QImage activeRow = rowImage(1);
        window.setActivePanel(window.leftPanel());
        QCOMPARE(rowImage(1), activeRow);
    }

    void copyBetweenPanels()
    {
        MainWindow window(&m_registry);
        window.show();
        window.leftPanel()->setLocation(Location::local(m_tmp.path() + QStringLiteral("/left")));
        window.rightPanel()->setLocation(Location::local(m_tmp.path() + QStringLiteral("/right")));
        QVERIFY(waitIdle(window.leftPanel()));
        QVERIFY(waitIdle(window.rightPanel()));

        Entry file =
            LocalProvider::entryFromFileInfo(QFileInfo(m_tmp.path() + QStringLiteral("/left/file.txt")));
        Entry folder =
            LocalProvider::entryFromFileInfo(QFileInfo(m_tmp.path() + QStringLiteral("/left/folder")));
        QSignalSpy done(&window, &MainWindow::transferFinished);
        TransferRequest request;
        request.sources = {file, folder};
        request.destination = Location::local(m_tmp.path() + QStringLiteral("/right"));
        request.destinationIsDirectory = true;
        TransferJob* job = window.startTransfer(request);
        QVERIFY(done.wait(5000));
        QCOMPARE(job->state(), JobState::Done);
        QVERIFY(QFileInfo::exists(m_tmp.path() + QStringLiteral("/right/file.txt")));
        QVERIFY(QFileInfo(m_tmp.path() + QStringLiteral("/right/folder")).isDir());
        QTRY_VERIFY(window.rightPanel()->model()->rowForName(QStringLiteral("file.txt")) > 0);
    }

    void transferMenuFollowsQueue()
    {
        MainWindow window(&m_registry);
        QAction* pauseAll = window.action(QStringLiteral("pauseAllTransfers"));
        QAction* resumeAll = window.action(QStringLiteral("resumeAllTransfers"));
        QAction* clearFinished = window.action(QStringLiteral("clearFinishedTransfers"));
        QVERIFY(!pauseAll->isEnabled());
        QVERIFY(!resumeAll->isEnabled());
        QVERIFY(!clearFinished->isEnabled());
        QVERIFY(window.action(QStringLiteral("transferSettings"))->isEnabled());

        QSignalSpy done(&window, &MainWindow::transferFinished);
        TransferRequest request;
        request.sources = {
            LocalProvider::entryFromFileInfo(QFileInfo(m_tmp.path() + QStringLiteral("/left/file.txt")))};
        request.destination = Location::local(m_tmp.path() + QStringLiteral("/right"));
        request.destinationIsDirectory = true;
        request.options.conflict = ConflictPolicy::Overwrite;
        window.startTransfer(request);
        QVERIFY(done.wait(5000));
        QVERIFY(!pauseAll->isEnabled());
        QVERIFY(!resumeAll->isEnabled());
        QVERIFY(clearFinished->isEnabled());

        clearFinished->trigger();
        QVERIFY(window.transferQueue()->jobs().isEmpty());
        QVERIFY(!clearFinished->isEnabled());
    }

    void resolveTargetText_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("base");
        QTest::addColumn<QString>("expected");
        QTest::addColumn<bool>("isDir");
        QTest::newRow("absolute-local") << "/tmp/x" << "/home" << "file:///tmp/x" << false;
        QTest::newRow("absolute-dir") << "/tmp/x/" << "/home" << "file:///tmp/x" << true;
        QTest::newRow("relative-name") << "new.txt" << "/home/me" << "file:///home/me/new.txt" << false;
        QTest::newRow("relative-up") << "../other/" << "/home/me" << "file:///home/other" << true;
        QTest::newRow("s3-absolute") << "s3://c/b/k" << "/home" << "s3://c/b/k" << false;
        QTest::newRow("s3-relative") << "sub/name" << "s3://c/b/dir/" << "s3://c/b/dir/sub/name" << false;
        QTest::newRow("s3-relative-dir") << "sub/" << "s3://c/b/dir/" << "s3://c/b/dir/sub/" << true;
    }

    void resolveTargetText()
    {
        QFETCH(QString, text);
        QFETCH(QString, base);
        QFETCH(QString, expected);
        QFETCH(bool, isDir);
#ifdef Q_OS_WIN
        if (text.startsWith(u'/') || base.startsWith(u'/'))
            QSKIP("Unix paths");
#endif
        bool dir = false;
        const Location l = MainWindow::resolveTarget(text, Location::fromString(base), &dir);
        QCOMPARE(l.toString(), expected);
        QCOMPARE(dir, isDir);
    }

    void statePersistsAcrossWindows()
    {
        {
            MainWindow window(&m_registry);
            window.rightPanel()->setLocation(Location::local(m_tmp.path() + QStringLiteral("/right")));
            QVERIFY(waitIdle(window.rightPanel()));
            window.close();
        }
        MainWindow window(&m_registry);
        QVERIFY(waitIdle(window.rightPanel()));
        QCOMPARE(window.rightPanel()->location(), Location::local(m_tmp.path() + QStringLiteral("/right")));
    }

    void headerColorsFromKdeColorScheme()
    {
#if !defined(Q_OS_UNIX) || defined(Q_OS_MACOS)
        QSKIP("kdeglobals is only looked up through $XDG_CONFIG_DIRS on Linux/BSD");
#endif
        // A KDE colour scheme found through $XDG_CONFIG_DIRS (test mode only redirects the
        // user config dir).
        QTemporaryDir xdg;
        QFile f(xdg.filePath(QStringLiteral("kdeglobals")));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("[Colors:Header]\nBackgroundNormal=10,20,30\nForegroundNormal=200,210,220\n"
                "[Colors:Header][Inactive]\nBackgroundNormal=40,50,60\nForegroundNormal=1,2,3\n");
        f.close();
        const QByteArray oldDirs = qgetenv("XDG_CONFIG_DIRS");
        const QByteArray oldDesktop = qgetenv("XDG_CURRENT_DESKTOP");
        const auto restore = qScopeGuard([&] {
            qputenv("XDG_CONFIG_DIRS", oldDirs);
            qputenv("XDG_CURRENT_DESKTOP", oldDesktop);
        });
        qputenv("XDG_CONFIG_DIRS", xdg.path().toLocal8Bit());
        qputenv("XDG_CURRENT_DESKTOP", "KDE");

        MainWindow window(&m_registry);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QColor bg(10, 20, 30);
        QCOMPARE(window.menuBar()->palette().color(QPalette::Active, QPalette::Window), bg);
        QCOMPARE(window.menuBar()->palette().color(QPalette::Inactive, QPalette::Window), QColor(40, 50, 60));
        QCOMPARE(window.centralWidget()->palette().color(QPalette::Active, QPalette::Window),
                 QPalette().color(QPalette::Active, QPalette::Window));
        auto* status = window.leftPanel()->findChild<QLabel*>(QStringLiteral("status"));
        QVERIFY(status);
        QCOMPARE(status->palette().color(QPalette::Active, QPalette::WindowText), QColor(200, 210, 220));
        // The list keeps the normal colours.
        QCOMPARE(window.leftPanel()->view()->palette().color(QPalette::Active, QPalette::Window),
                 QPalette().color(QPalette::Active, QPalette::Window));

        // The status bar is always there, also without a message.
        QVERIFY(window.statusBar()->isVisible());
        QCOMPARE(window.statusBar()->contentsMargins(), QMargins(0, 3, 0, 3));
        window.statusBar()->showMessage(QStringLiteral("hello"));
        QTRY_COMPARE(window.statusBar()->palette().color(QPalette::Active, QPalette::Window), bg);
        window.statusBar()->clearMessage();
        QVERIFY(window.statusBar()->isVisible());

        // Transfers dock: frame and toolbar take the header colours, the job list does not.
        TransferDock* dock = window.transferDock();
        QCOMPARE(dock->palette().color(QPalette::Active, QPalette::WindowText), QColor(200, 210, 220));
        auto* toolBar = dock->findChild<QToolBar*>();
        QVERIFY(toolBar);
        QCOMPARE(toolBar->palette().color(QPalette::Active, QPalette::ButtonText), QColor(200, 210, 220));
        QCOMPARE(dock->view()->palette().color(QPalette::Active, QPalette::Window),
                 QPalette().color(QPalette::Active, QPalette::Window));
        QCOMPARE(dock->view()->header()->palette().color(QPalette::Active, QPalette::Button),
                 QPalette().color(QPalette::Active, QPalette::Button));
    }
};

QTEST_MAIN(TestMainWindow)
#include "tst_mainwindow.moc"
