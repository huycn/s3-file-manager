// Customizable shortcuts and the command palette (task 10.8).

#include "core/Places.h"
#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "providers/local/LocalProvider.h"
#include "ui/CommandPalette.h"
#include "ui/Shortcuts.h"
#include "ui/dialogs/ShortcutsDialog.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/panel/PanelTabs.h"
#include "ui/panel/PanelView.h"
#include "ui/panel/PanelWidget.h"

#include <QAction>
#include <QDir>
#include <QKeySequenceEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeWidget>

using namespace s3fm;
using namespace Qt::StringLiterals;

namespace {

QKeySequence K(const QString& portable)
{
    return QKeySequence::fromString(portable, QKeySequence::PortableText);
}

QString buttonText(MainWindow& window, int index)
{
    auto* bar = window.findChild<QWidget*>(u"functionKeyBar"_s);
    const auto buttons = bar->findChildren<QPushButton*>();
    return buttons.value(index) ? buttons.value(index)->text() : QString();
}

} // namespace

class TestShortcuts : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    ProviderRegistry m_registry;

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(u"s3fm-tests"_s);
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        QVERIFY(QDir().mkpath(m_tmp.filePath(u"a/sub"_s)));
    }

    void init() { QSettings().clear(); }

    void problems_data()
    {
        QTest::addColumn<QString>("keys");
        QTest::addColumn<bool>("allowed");
        QTest::newRow("empty") << QString() << true;
        QTest::newRow("F5") << u"F5"_s << true;
        QTest::newRow("Shift+F6") << u"Shift+F6"_s << true;
        QTest::newRow("Delete") << u"Del"_s << true;
        QTest::newRow("Ctrl+T") << u"Ctrl+T"_s << true;
        QTest::newRow("Alt+Down") << u"Alt+Down"_s << true;
        QTest::newRow("Meta+X") << u"Meta+X"_s << true;
        QTest::newRow("letter") << u"A"_s << false;
        QTest::newRow("Shift+letter") << u"Shift+A"_s << false;
        QTest::newRow("Space") << u"Space"_s << false;
        QTest::newRow("Return") << u"Return"_s << false;
        QTest::newRow("Tab") << u"Tab"_s << false;
        QTest::newRow("Ctrl+PgUp") << u"Ctrl+PgUp"_s << false;
        QTest::newRow("Ctrl+Shift+PgUp") << u"Ctrl+Shift+PgUp"_s << true;
        QTest::newRow("two chords") << u"Ctrl+K, Ctrl+C"_s << false;
    }

    void problems()
    {
        QFETCH(QString, keys);
        QFETCH(bool, allowed);
        QCOMPARE(shortcutProblem(K(keys)).isEmpty(), allowed);
    }

    void resolveTakesKeysFromDefaults()
    {
        const ShortcutMap defaults = {{u"view"_s, {K(u"F3"_s)}},
                                      {u"copy"_s, {K(u"F5"_s)}},
                                      {u"rename"_s, {K(u"Shift+F6"_s), K(u"F2"_s)}}};
        const ShortcutMap overrides = {{u"view"_s, {K(u"F5"_s), K(u"A"_s)}}, // "A" is not allowed
                                       {u"rename"_s, {}},                    // cleared
                                       {u"gone"_s, {K(u"F9"_s)}}};           // no such command
        const ShortcutMap resolved = resolveShortcuts(defaults, overrides);
        QCOMPARE(resolved.value(u"view"_s), QList<QKeySequence>{K(u"F5"_s)});
        QVERIFY(resolved.value(u"copy"_s).isEmpty());
        QVERIFY(resolved.value(u"rename"_s).isEmpty());
        QVERIFY(!resolved.contains(u"gone"_s));
        QCOMPARE(shortcutOwner(resolved, K(u"F5"_s)), u"view"_s);
        QCOMPARE(shortcutOwner(resolved, K(u"F5"_s), u"view"_s), QString());
    }

    void overridesPersistOnlyDifferences()
    {
        const QString file = m_tmp.filePath(u"shortcuts.ini"_s);
        const ShortcutMap defaults = {{u"copy"_s, {K(u"F5"_s)}}, {u"quit"_s, {K(u"F10"_s), K(u"Ctrl+Q"_s)}}};
        ShortcutMap chosen = defaults;
        chosen[u"quit"_s] = {};
        chosen[u"copy"_s] = {K(u"F5"_s), K(u"Ctrl+Alt+C"_s)};
        {
            QSettings settings(file, QSettings::IniFormat);
            saveShortcutOverrides(settings, chosen, defaults);
        }
        QSettings settings(file, QSettings::IniFormat);
        QCOMPARE(settings.value(u"shortcuts/copy"_s).toString(), u"F5; Ctrl+Alt+C"_s);
        QCOMPARE(settings.value(u"shortcuts/quit"_s).toString(), QString());
        QVERIFY(settings.contains(u"shortcuts/quit"_s));
        const ShortcutMap loaded = loadShortcutOverrides(settings);
        QCOMPARE(loaded.size(), 2);
        QCOMPARE(loaded.value(u"copy"_s), chosen.value(u"copy"_s));
        QVERIFY(loaded.value(u"quit"_s).isEmpty());

        // Back to the defaults: nothing stored.
        saveShortcutOverrides(settings, defaults, defaults);
        QVERIFY(loadShortcutOverrides(settings).isEmpty());
    }

    void windowAppliesAndSaves()
    {
        {
            MainWindow window(&m_registry);
            QCOMPARE(buttonText(window, 2), u"F5 Copy"_s);
            ShortcutMap shortcuts = window.currentShortcuts();
            QCOMPARE(shortcuts, window.defaultShortcuts());
            shortcuts[u"copy"_s] = {K(u"Ctrl+Alt+C"_s)};
            shortcuts[u"view"_s] = {K(u"F3"_s), K(u"F5"_s)};
            window.setShortcuts(shortcuts);
            QCOMPARE(window.action(u"copy"_s)->shortcuts(), QList<QKeySequence>{K(u"Ctrl+Alt+C"_s)});
            QCOMPARE(buttonText(window, 2), K(u"Ctrl+Alt+C"_s).toString(QKeySequence::NativeText) + u" Copy"_s);
            QCOMPARE(buttonText(window, 0), u"F3 View"_s);
        }
        MainWindow window(&m_registry);
        QCOMPARE(window.action(u"copy"_s)->shortcuts(), QList<QKeySequence>{K(u"Ctrl+Alt+C"_s)});
        QCOMPARE(window.action(u"view"_s)->shortcuts(), (QList<QKeySequence>{K(u"F3"_s), K(u"F5"_s)}));
        QCOMPARE(QSettings().value(u"shortcuts/view"_s).toString(), u"F3; F5"_s);

        // The key works.
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QSignalSpy triggered(window.action(u"newTab"_s), &QAction::triggered);
        ShortcutMap shortcuts = window.currentShortcuts();
        shortcuts[u"newTab"_s] = {K(u"Ctrl+Alt+N"_s)};
        window.setShortcuts(shortcuts);
        QTest::keyClick(window.leftPanel()->view(), Qt::Key_T, Qt::ControlModifier);
        QCOMPARE(triggered.size(), 0);
        QTest::keyClick(window.leftPanel()->view(), Qt::Key_N, Qt::ControlModifier | Qt::AltModifier);
        QCOMPARE(triggered.size(), 1);
        QCOMPARE(window.leftTabs()->count(), 2);

        window.setShortcuts(window.defaultShortcuts());
        QVERIFY(loadShortcutOverrides(*std::make_unique<QSettings>()).isEmpty());
        QCOMPARE(window.action(u"copy"_s)->shortcut(), K(u"F5"_s));
    }

    void savedKeyWinsOverDefault()
    {
        // As if a newer version gave F5 to "view" while the user had it elsewhere.
        QSettings().setValue(u"shortcuts/view"_s, u"F5"_s);
        MainWindow window(&m_registry);
        QCOMPARE(window.action(u"view"_s)->shortcuts(), QList<QKeySequence>{K(u"F5"_s)});
        QVERIFY(window.action(u"copy"_s)->shortcuts().isEmpty());
        QCOMPARE(buttonText(window, 0), u"F5 View"_s);
        QCOMPARE(buttonText(window, 2), u"Copy"_s);
    }

    void dialogEdits()
    {
        MainWindow window(&m_registry);
        QList<ShortcutsDialog::Command> commands;
        for (const QString& id : {u"copy"_s, u"newTab"_s, u"quit"_s}) {
            QString text = window.action(id)->text();
            commands.push_back({id, text.remove(u'&'), window.menuOf(id), {}, window.defaultShortcuts().value(id)});
        }
        ShortcutsDialog dialog(commands, window.currentShortcuts(), {{u"Tab"_s, u"Switch panel"_s}});
        QStringList questions;
        bool answer = false;
        dialog.setConfirmer([&](const QString& q) {
            questions.push_back(q);
            return answer;
        });
        QCOMPARE(dialog.list()->topLevelItemCount(), 4);
        QCOMPARE(dialog.list()->topLevelItem(0)->text(1), u"File"_s);
        QVERIFY(!(dialog.list()->topLevelItem(3)->flags() & Qt::ItemIsSelectable)); // fixed key

        dialog.selectCommand(u"copy"_s);
        QCOMPARE(dialog.primaryEdit()->keySequence(), K(u"F5"_s));
        QVERIFY(!dialog.assign(0, K(u"A"_s)));
        QVERIFY(!dialog.assign(0, K(u"Ctrl+T"_s))); // used by New Tab: declined
        QCOMPARE(questions.size(), 1);
        QVERIFY(questions.first().contains(u"New Tab"_s));
        QCOMPARE(dialog.shortcuts().value(u"copy"_s), QList<QKeySequence>{K(u"F5"_s)});
        answer = true;
        QVERIFY(dialog.assign(1, K(u"Ctrl+T"_s)));
        QCOMPARE(dialog.shortcuts().value(u"copy"_s), (QList<QKeySequence>{K(u"F5"_s), K(u"Ctrl+T"_s)}));
        QVERIFY(dialog.shortcuts().value(u"newTab"_s).isEmpty());
        QVERIFY(dialog.list()->topLevelItem(0)->font(0).bold()); // changed
        QCOMPARE(dialog.alternativeEdit()->keySequence(), K(u"Ctrl+T"_s));
        // Main = alternative: one key.
        QVERIFY(dialog.assign(0, K(u"Ctrl+T"_s)));
        QCOMPARE(dialog.shortcuts().value(u"copy"_s), QList<QKeySequence>{K(u"Ctrl+T"_s)});

        // Filter by key.
        dialog.filter()->setText(u"F10"_s);
        QVERIFY(dialog.list()->topLevelItem(0)->isHidden());
        QVERIFY(!dialog.list()->topLevelItem(2)->isHidden());
        QCOMPARE(dialog.list()->currentItem(), dialog.list()->topLevelItem(2));
        dialog.filter()->clear();

        dialog.selectCommand(u"copy"_s);
        dialog.resetCurrent();
        QCOMPARE(dialog.shortcuts().value(u"copy"_s), QList<QKeySequence>{K(u"F5"_s)});
        QVERIFY(!dialog.list()->topLevelItem(0)->font(0).bold());
        dialog.selectCommand(u"newTab"_s);
        dialog.primaryEdit()->clear(); // the clear button
        QVERIFY(dialog.shortcuts().value(u"newTab"_s).isEmpty());
        dialog.resetAll();
        QCOMPARE(dialog.shortcuts().value(u"newTab"_s), QList<QKeySequence>{K(u"Ctrl+T"_s)});
    }

    void paletteRunsCommands()
    {
        MainWindow window(&m_registry);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.leftPanel()->setLocation(Location::local(m_tmp.filePath(u"a"_s)));
        QTRY_COMPARE(window.leftPanel()->location(), Location::local(m_tmp.filePath(u"a"_s)));

        QTest::keyClick(window.leftPanel()->view(), Qt::Key_P, Qt::ControlModifier | Qt::ShiftModifier);
        CommandPalette* palette = window.commandPalette();
        QVERIFY(palette);
        QTRY_VERIFY(palette->isVisible());
        QVERIFY(!palette->shownIds().contains(u"action:commandPalette"_s));
        QVERIFY(palette->shownIds().contains(u"action:copy"_s));

        QTest::keyClicks(palette->field(), u"cmp pan"_s);
        QCOMPARE(palette->shownIds().value(0), u"action:comparePanels"_s);
        palette->field()->clear();
        QTest::keyClicks(palette->field(), u"new tab"_s);
        QCOMPARE(palette->shownIds().value(0), u"action:newTab"_s);
        QTest::keyClick(palette->field(), Qt::Key_Return);
        QVERIFY(!palette->isVisible());
        QTRY_COMPARE(window.leftTabs()->count(), 2);
        QCOMPARE(QSettings().value(u"commandPalette/recent"_s).toStringList(), QStringList{u"action:newTab"_s});

        // Recently run first; Esc closes without running anything.
        window.showCommandPalette();
        QCOMPARE(palette->shownIds().value(0), u"action:newTab"_s);
        QTest::keyClick(palette->field(), Qt::Key_Escape);
        QVERIFY(!palette->isVisible());
        QCOMPARE(window.leftTabs()->count(), 2);

        // Bookmarks and recent locations are there too.
        const Location sub = Location::local(m_tmp.filePath(u"a/sub"_s));
        window.places()->addBookmark(Bookmark{u"Zebra place"_s, sub});
        window.showCommandPalette();
        QVERIFY(palette->shownIds().contains(u"recent:"_s + Location::local(m_tmp.filePath(u"a"_s)).toString()));
        QTest::keyClicks(palette->field(), u"zebra"_s);
        QCOMPARE(palette->shownIds().value(0), u"bookmark:"_s + sub.asDirectory().toString());
        QTest::keyClick(palette->field(), Qt::Key_Down);
        QTest::keyClick(palette->field(), Qt::Key_Up);
        QTest::keyClick(palette->field(), Qt::Key_Enter);
        QTRY_COMPARE(window.leftPanel()->location(), sub);

        // Checkable commands show their state.
        window.showCommandPalette();
        QTest::keyClicks(palette->field(), u"hidden files"_s);
        auto* list = palette->findChild<QTreeWidget*>();
        QCOMPARE(list->topLevelItem(0)->checkState(0), Qt::Unchecked);
        palette->close();
    }
};

QTEST_MAIN(TestShortcuts)
#include "tst_shortcuts.moc"
