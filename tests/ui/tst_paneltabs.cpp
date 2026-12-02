// Panel tabs, bookmarks and recent locations (task 10.5).

#include "core/Places.h"
#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "models/EntrySortProxy.h"
#include "providers/local/LocalProvider.h"
#include "ui/dialogs/BookmarksDialog.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/panel/PanelTabs.h"
#include "ui/panel/PanelView.h"
#include "ui/panel/PanelWidget.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QHeaderView>
#include <QInputDialog>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>

using namespace s3fm;
using namespace Qt::StringLiterals;

namespace {

bool waitIdle(PanelWidget* panel)
{
    return QTest::qWaitFor([&] { return !panel->model()->isLoading(); }, 10000);
}

void setCurrentRow(PanelWidget* panel, const QString& name)
{
    const int row = panel->model()->rowForName(name);
    QVERIFY(row >= 0);
    panel->view()->setCurrentIndex(panel->proxy()->mapFromSource(panel->model()->index(row, 0)));
}

QMenu* menuNamed(MainWindow& window, const QString& title)
{
    const auto actions = window.menuBar()->actions();
    for (QAction* a : actions) {
        if (a->menu() && a->text().remove(u'&') == title)
            return a->menu();
    }
    return nullptr;
}

} // namespace

class TestPanelTabs : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    ProviderRegistry m_registry;

    Location dir(const QString& name) const { return Location::local(m_tmp.filePath(name)); }

    // A shown window with the left panel in `a` and the right one in `b`.
    void open(MainWindow& window, const QString& left = u"a"_s, const QString& right = u"b"_s)
    {
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.leftPanel()->setLocation(dir(left));
        window.rightPanel()->setLocation(dir(right));
        QVERIFY(waitIdle(window.leftPanel()));
        QVERIFY(waitIdle(window.rightPanel()));
        window.setActivePanel(window.leftPanel());
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(u"s3fm-tests"_s);
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        for (const char* d : {"a/sub", "a/other", "b", "c"})
            QVERIFY(QDir().mkpath(m_tmp.filePath(QString::fromLatin1(d))));
        for (const char* name : {"a/file.txt", "c/only-c.txt"}) {
            QFile f(m_tmp.filePath(QString::fromLatin1(name)));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("x");
        }
    }

    void init() { QSettings().clear(); }

    void newTabCopiesLocationAndView()
    {
        MainWindow window(&m_registry);
        open(window);
        PanelTabs* tabs = window.leftTabs();
        QCOMPARE(tabs->count(), 1);
        QVERIFY(!tabs->tabBar()->isVisible()); // one tab: no tab bar
        PanelWidget* first = window.leftPanel();
        first->view()->setColumnHidden(EntryListModel::TypeColumn, true);
        first->view()->sortByColumn(EntryListModel::SizeColumn, Qt::DescendingOrder);

        window.action(u"newTab"_s)->trigger();
        QCOMPARE(tabs->count(), 2);
        QVERIFY(tabs->tabBar()->isVisible());
        PanelWidget* second = window.leftPanel();
        QVERIFY(second != first);
        QCOMPARE(tabs->currentIndex(), 1);
        QCOMPARE(window.activePanel(), second);
        QCOMPARE(tabs->locationOf(1), dir(u"a"_s)); // before the listing arrives
        QVERIFY(waitIdle(second));
        QVERIFY(second->isActive());
        QVERIFY(!first->isActive());
        QCOMPARE(second->location(), dir(u"a"_s));
        QVERIFY(second->view()->isColumnHidden(EntryListModel::TypeColumn));
        QCOMPARE(second->view()->header()->sortIndicatorSection(), int(EntryListModel::SizeColumn));
        QCOMPARE(tabs->tabBar()->tabText(1), u"a"_s);
        QCOMPARE(tabs->tabBar()->tabToolTip(1), dir(u"a"_s).displayString());

        // Each tab keeps its own folder; the title follows it.
        second->setLocation(dir(u"a/sub"_s));
        QVERIFY(waitIdle(second));
        QCOMPARE(tabs->tabBar()->tabText(1), u"sub"_s);
        tabs->setCurrentIndex(0);
        QCOMPARE(window.leftPanel(), first);
        QCOMPARE(window.activePanel(), first);
        QCOMPARE(first->location(), dir(u"a"_s));
        QCOMPARE(window.allPanels().size(), 3);
        QCOMPARE(window.tabsOf(second), tabs);
        QCOMPARE(window.tabsOf(window.rightPanel()), window.rightTabs());
    }

    void keyboardSwitchesAndCloses()
    {
        MainWindow window(&m_registry);
        open(window);
        PanelTabs* tabs = window.leftTabs();
        QTest::keyClick(window.leftPanel()->view(), Qt::Key_T, Qt::ControlModifier);
        QTest::keyClick(window.leftPanel()->view(), Qt::Key_T, Qt::ControlModifier);
        QCOMPARE(tabs->count(), 3);
        QCOMPARE(tabs->currentIndex(), 2);
        QTest::keyClick(window.leftPanel()->view(), Qt::Key_Tab, Qt::ControlModifier);
        QCOMPARE(tabs->currentIndex(), 0); // wraps around
        QTest::keyClick(window.leftPanel()->view(), Qt::Key_Backtab, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(tabs->currentIndex(), 2);
        QVERIFY(window.leftPanel()->view()->hasFocus());

        // Plain Tab still switches sides; Ctrl+Tab there works on the right side.
        QTest::keyClick(window.leftPanel()->view(), Qt::Key_Tab);
        QCOMPARE(window.activePanel(), window.rightPanel());
        QTest::keyClick(window.rightPanel()->view(), Qt::Key_Tab, Qt::ControlModifier);
        QCOMPARE(window.rightTabs()->count(), 1);
        QCOMPARE(tabs->count(), 3);

        QTest::keyClick(window.rightPanel()->view(), Qt::Key_Tab);
        QPointer<PanelWidget> closing = window.leftPanel();
        QTest::keyClick(window.leftPanel()->view(), Qt::Key_W, Qt::ControlModifier);
        QCOMPARE(tabs->count(), 2);
        QCOMPARE(tabs->currentIndex(), 1); // the one before (no tab after it)
        QCOMPARE(window.activePanel(), window.leftPanel());
        QTRY_VERIFY(closing.isNull());
        window.action(u"closeTab"_s)->trigger();
        window.action(u"closeTab"_s)->trigger(); // the last one stays
        QCOMPARE(tabs->count(), 1);
        QVERIFY(!tabs->tabBar()->isVisible());
        QCOMPARE(window.allPanels().size(), 2);
    }

    void openInNewTabStaysInBackground()
    {
        MainWindow window(&m_registry);
        open(window);
        PanelWidget* panel = window.leftPanel();
        setCurrentRow(panel, u"sub"_s);
        QTest::keyClick(panel->view(), Qt::Key_Up, Qt::ControlModifier);
        PanelTabs* tabs = window.leftTabs();
        QCOMPARE(tabs->count(), 2);
        QCOMPARE(window.leftPanel(), panel); // still shown
        QCOMPARE(panel->currentEntry()->name, u"sub"_s);
        QVERIFY(waitIdle(tabs->panel(1)));
        QCOMPARE(tabs->panel(1)->location(), dir(u"a/sub"_s));
        QCOMPARE(tabs->tabBar()->tabText(1), u"sub"_s);

        // On a file: the panel's own folder.
        setCurrentRow(panel, u"file.txt"_s);
        window.action(u"openInNewTab"_s)->trigger();
        QCOMPARE(tabs->count(), 3);
        QCOMPARE(tabs->locationOf(1), dir(u"a"_s)); // inserted after the current tab
    }

    void tabBarMouse()
    {
        MainWindow window(&m_registry);
        open(window);
        window.leftTabs()->addTab(dir(u"c"_s));
        window.rightTabs()->addTab(dir(u"c"_s));
        window.setActivePanel(window.leftPanel());
        QTabBar* bar = window.rightTabs()->tabBar();
        QVERIFY(QTest::qWaitForWindowExposed(bar));

        // Clicking a tab of the other side switches to it and activates that side.
        QTest::mouseClick(bar, Qt::LeftButton, {}, bar->tabRect(0).center());
        QCOMPARE(window.rightTabs()->currentIndex(), 0);
        QCOMPARE(window.activePanel(), window.rightPanel());
        QCOMPARE(window.rightPanel()->location(), dir(u"b"_s));
        // Clicking the current tab of the inactive side activates it too.
        window.setActivePanel(window.leftPanel());
        QTest::mouseClick(bar, Qt::LeftButton, {}, bar->tabRect(0).center());
        QCOMPARE(window.activePanel(), window.rightPanel());

        // Middle click closes; double click on the empty area opens a tab.
        QTest::mouseClick(bar, Qt::MiddleButton, {}, bar->tabRect(1).center());
        QCOMPARE(window.rightTabs()->count(), 1);
        QTabBar* left = window.leftTabs()->tabBar();
        const QPoint empty(left->tabRect(1).right() + 20, left->tabRect(1).center().y());
        QTest::mouseDClick(left, Qt::LeftButton, {}, empty);
        QCOMPARE(window.leftTabs()->count(), 3);
    }

    void switchingTabsDropsComparison()
    {
        MainWindow window(&m_registry);
        open(window, u"a"_s, u"c"_s);
        window.leftTabs()->addTab(dir(u"b"_s), false);
        QSignalSpy done(&window, &MainWindow::compareFinished);
        window.comparePanelsWith(CompareOptions{});
        QVERIFY(done.wait(5000));
        QVERIFY(window.leftPanel()->hasCompareMarks());
        QVERIFY(window.rightPanel()->hasCompareMarks());
        window.leftTabs()->setCurrentIndex(1);
        QVERIFY(!window.leftTabs()->panel(0)->hasCompareMarks());
        QVERIFY(!window.rightPanel()->hasCompareMarks());
    }

    void backgroundTabsRefreshWhenShown()
    {
        MainWindow window(&m_registry);
        open(window, u"c"_s, u"b"_s);
        PanelWidget* background = window.leftPanel();
        window.leftTabs()->addTab(dir(u"b"_s));
        const int before = background->model()->rowCount();
        QFile f(m_tmp.filePath(u"c/new.txt"_s));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.close();
        background->refreshWhenShown(); // hidden: waits
        QVERIFY(!background->model()->isLoading());
        window.leftTabs()->setCurrentIndex(0);
        QTRY_VERIFY(background->model()->rowForName(u"new.txt"_s) >= 0);
        QVERIFY(background->model()->rowCount() > before);
        QFile::remove(m_tmp.filePath(u"c/new.txt"_s));
    }

    void tabsPersist()
    {
        {
            MainWindow window(&m_registry);
            open(window);
            window.leftTabs()->addTab(dir(u"a/sub"_s));
            window.leftTabs()->addTab(dir(u"c"_s));
            window.leftTabs()->setCurrentIndex(1);
            window.leftPanel()->view()->setColumnHidden(EntryListModel::TypeColumn, true);
            QVERIFY(window.close());
        }
        MainWindow window(&m_registry);
        PanelTabs* tabs = window.leftTabs();
        QCOMPARE(tabs->count(), 3);
        QCOMPARE(tabs->currentIndex(), 1);
        QVERIFY(waitIdle(window.leftPanel()));
        QVERIFY(waitIdle(window.rightPanel()));
        QCOMPARE(window.leftPanel()->location(), dir(u"a/sub"_s));
        QCOMPARE(window.rightTabs()->count(), 1);
        QCOMPARE(window.rightPanel()->location(), dir(u"b"_s));
        // Background tabs list their folder only when first shown.
        QVERIFY(!tabs->panel(0)->location().isValid());
        QCOMPARE(tabs->locationOf(0), dir(u"a"_s));
        QCOMPARE(tabs->locationOf(2), dir(u"c"_s));
        QCOMPARE(tabs->tabBar()->tabText(2), u"c"_s);
        QVERIFY(tabs->panel(2)->view()->isColumnHidden(EntryListModel::TypeColumn));
        tabs->setCurrentIndex(2);
        QCOMPARE(tabs->locationOf(2), dir(u"c"_s));
        QVERIFY(waitIdle(window.leftPanel()));
        QCOMPARE(window.leftPanel()->location(), dir(u"c"_s));
        QVERIFY(!tabs->panel(0)->location().isValid());
        // Saved again before being shown: kept.
        QVERIFY(window.close());
        MainWindow again(&m_registry);
        QCOMPARE(again.leftTabs()->count(), 3);
        QCOMPARE(again.leftTabs()->locationOf(0), dir(u"a"_s));
        QCOMPARE(again.leftTabs()->currentIndex(), 2);
    }

    void olderSettingsGiveOneTab()
    {
        QSettings settings;
        settings.setValue(u"panels/left/location"_s, dir(u"c"_s).toString());
        settings.sync();
        MainWindow window(&m_registry);
        QCOMPARE(window.leftTabs()->count(), 1);
        QVERIFY(waitIdle(window.leftPanel()));
        QCOMPARE(window.leftPanel()->location(), dir(u"c"_s));
    }

    void recentLocations()
    {
        MainWindow window(&m_registry);
        open(window);
        PlacesStore* places = window.places();
        QVERIFY(places->recent().contains(dir(u"b"_s)));
        window.leftPanel()->setLocation(dir(u"a/sub"_s));
        QVERIFY(waitIdle(window.leftPanel()));
        QCOMPARE(places->recent().first(), dir(u"a/sub"_s));
        QVERIFY(places->recent().contains(dir(u"a"_s)));
        // Search results are not a place.
        SearchCriteria criteria;
        criteria.pattern = u"*.txt"_s;
        window.leftPanel()->startSearch(dir(u"a"_s), criteria);
        QTRY_VERIFY(!window.leftPanel()->isSearching());
        QCOMPARE(places->recent().first(), dir(u"a/sub"_s));
        QCOMPARE(window.leftTabs()->tabBar()->isVisible(), false);
        QCOMPARE(PanelTabs::tabTitle(dir(u"a"_s), true), u"a (search)"_s);

        // Saved as they change.
        QSettings settings;
        QCOMPARE(settings.value(u"places/recentLocations"_s).toStringList().first(), dir(u"a/sub"_s).toString());
        MainWindow other(&m_registry);
        QCOMPARE(other.places()->recent().first(), dir(u"a/sub"_s));
    }

    void bookmarksMenu()
    {
        MainWindow window(&m_registry);
        open(window);
        window.places()->addBookmark(Bookmark{u"Sub & more"_s, dir(u"a/sub"_s)});
        window.places()->addBookmark(Bookmark{u"C"_s, dir(u"c"_s)});
        QMenu* menu = menuNamed(window, u"Bookmarks"_s);
        QVERIFY(menu);
        window.setActivePanel(window.rightPanel()); // entries open in the active panel
        QMetaObject::invokeMethod(menu, "aboutToShow");
        QStringList texts;
        QAction* second = nullptr;
        const auto actions = menu->actions();
        for (QAction* a : actions) {
            texts.push_back(a->text());
            if (a->text().endsWith(u"C"_s))
                second = a;
        }
        QVERIFY2(texts.contains(u"&1  Sub && more"_s), qPrintable(texts.join(u'|')));
        QVERIFY(second);
        second->trigger();
        QVERIFY(waitIdle(window.rightPanel()));
        QCOMPARE(window.rightPanel()->location(), dir(u"c"_s));

        // The places menu of a panel lists them too, and recent locations.
        QMenu* places = nullptr;
        const auto buttons = window.leftPanel()->findChildren<QToolButton*>();
        for (QToolButton* b : buttons) {
            if (b->menu())
                places = b->menu();
        }
        QVERIFY(places);
        QMetaObject::invokeMethod(places, "aboutToShow");
        QStringList placeTexts;
        QMenu* recent = nullptr;
        const auto placeActions = places->actions();
        for (QAction* a : placeActions) {
            placeTexts.push_back(a->text());
            if (a->menu() && a->text() == u"Recent Locations"_s)
                recent = a->menu();
        }
        QVERIFY2(placeTexts.contains(u"Sub && more"_s), qPrintable(placeTexts.join(u'|')));
        QVERIFY(recent);
        QCOMPARE(recent->actions().first()->text(), dir(u"c"_s).displayString());
        QSettings settings;
        QCOMPARE(settings.value(u"places/bookmarks/size"_s).toInt(), 2);
        MainWindow other(&m_registry);
        QCOMPARE(other.places()->bookmarks().size(), 2);
        QCOMPARE(other.places()->bookmarks().first().name, u"Sub & more"_s);
    }

    void addBookmarkAsks()
    {
        MainWindow window(&m_registry);
        open(window);
        QTimer::singleShot(0, [] {
            auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            QCOMPARE(dialog->textValue(), u"a"_s);
            dialog->setTextValue(u"Project A"_s);
            dialog->accept();
        });
        window.action(u"addBookmark"_s)->trigger();
        QCOMPARE(window.places()->bookmarks().size(), 1);
        QCOMPARE(window.places()->bookmarks().first().name, u"Project A"_s);
        // Again: refused without asking.
        window.action(u"addBookmark"_s)->trigger();
        QCOMPARE(window.places()->bookmarks().size(), 1);
    }

    void startupLocations()
    {
        MainWindow window(&m_registry);
        open(window, u"b"_s, u"b"_s);
        window.setActivePanel(window.leftPanel());
        // Command line (task 10.9): a file opens its folder with it selected; the side of the
        // first location becomes active.
        QSignalSpy opened(&window, &MainWindow::startupLocationsOpened);
        window.openStartupLocations({}, Location::local(m_tmp.filePath(u"a/file.txt"_s)), false);
        QVERIFY(opened.wait(5000));
        QVERIFY(waitIdle(window.rightPanel()));
        QCOMPARE(window.rightPanel()->location(), dir(u"a"_s));
        QTRY_COMPARE(window.rightPanel()->currentEntry()->name, u"file.txt"_s);
        QCOMPARE(window.activePanel(), window.rightPanel());
        QCOMPARE(window.rightTabs()->count(), 1);

        // New tabs keep the restored ones.
        window.setActivePanel(window.rightPanel());
        window.openStartupLocations(dir(u"c"_s), dir(u"a/sub"_s), true);
        QVERIFY(opened.wait(5000));
        QCOMPARE(opened.size(), 2);
        QCOMPARE(window.leftTabs()->count(), 2);
        QCOMPARE(window.rightTabs()->count(), 2);
        QCOMPARE(window.leftTabs()->locationOf(1), dir(u"c"_s));
        QCOMPARE(window.rightTabs()->locationOf(1), dir(u"a/sub"_s));
        QCOMPARE(window.activePanel(), window.leftPanel());
        QCOMPARE(window.leftTabs()->locationOf(0), dir(u"b"_s));

        window.openStartupLocations({}, {}, false);
        QCOMPARE(opened.size(), 3);
    }

    void manageBookmarksDialog()
    {
        const QList<Bookmark> list = {Bookmark{u"A"_s, dir(u"a"_s)}, Bookmark{u"B"_s, dir(u"b"_s)},
                                      Bookmark{u"C"_s, Location::s3(u"conn"_s, u"bkt"_s, u"p/"_s)}};
        BookmarksDialog dialog(list);
        QCOMPARE(dialog.bookmarks(), list);
        QTreeWidget* tree = dialog.list();
        tree->setCurrentItem(tree->topLevelItem(2));
        dialog.moveCurrent(-1);
        QCOMPARE(dialog.bookmarks()[1].name, u"C"_s);
        QCOMPARE(dialog.bookmarks()[1].location, list[2].location);
        tree->setCurrentItem(tree->topLevelItem(0));
        dialog.moveCurrent(-1); // already first
        dialog.removeCurrent();
        QCOMPARE(dialog.bookmarks().size(), 2);
        tree->topLevelItem(0)->setText(0, u"Renamed"_s);
        QCOMPARE(dialog.bookmarks().first().name, u"Renamed"_s);

        tree->topLevelItem(1)->setText(1, u"not an address"_s);
        QTimer::singleShot(0, [] {
            if (QWidget* box = QApplication::activeModalWidget())
                box->close();
        });
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Rejected)); // refused, still open
        tree->topLevelItem(1)->setText(1, dir(u"c"_s).displayString());
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(dialog.bookmarks()[1].location, dir(u"c"_s));
    }
};

QTEST_MAIN(TestPanelTabs)
#include "tst_paneltabs.moc"
