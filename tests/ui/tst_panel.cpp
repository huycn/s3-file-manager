#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "models/EntrySortProxy.h"
#include "providers/local/LocalProvider.h"
#include "ui/panel/PanelView.h"
#include "ui/panel/PanelWidget.h"

#include <QDir>
#include <QFile>
#include <QHeaderView>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace s3fm;

class TestPanel : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    ProviderRegistry m_registry;

    static bool waitIdle(PanelWidget& panel)
    {
        return QTest::qWaitFor([&] { return !panel.model()->isLoading(); }, 5000);
    }

    static QString currentName(PanelWidget& panel)
    {
        return panel.view()->currentIndex().siblingAtColumn(0).data(EntryListModel::SortRole).toString();
    }

    static void setCurrent(PanelWidget& panel, const QString& name)
    {
        for (int r = 0; r < panel.proxy()->rowCount(); ++r) {
            const QModelIndex idx = panel.proxy()->index(r, 0);
            if (idx.data(EntryListModel::SortRole).toString() == name) {
                panel.view()->selectionModel()->setCurrentIndex(idx, QItemSelectionModel::NoUpdate);
                return;
            }
        }
        QFAIL(qPrintable(QStringLiteral("no row named %1").arg(name)));
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        QDir().mkpath(m_tmp.path() + QStringLiteral("/alpha/inner"));
        QDir().mkpath(m_tmp.path() + QStringLiteral("/beta"));
        for (const char* name : {"one.txt", "two.txt", "three.txt"}) {
            QFile f(m_tmp.path() + u'/' + QLatin1String(name));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("data");
        }
    }

    void enterAndBackspaceNavigate()
    {
        PanelWidget panel(&m_registry);
        panel.show();
        panel.setLocation(Location::local(m_tmp.path()));
        QVERIFY(waitIdle(panel));
        QCOMPARE(currentName(panel), QStringLiteral("..")); // first row

        setCurrent(panel, QStringLiteral("alpha"));
        QTest::keyClick(panel.view(), Qt::Key_Return);
        QVERIFY(waitIdle(panel));
        QCOMPARE(panel.location(), Location::local(m_tmp.path() + QStringLiteral("/alpha")));

        QTest::keyClick(panel.view(), Qt::Key_Backspace);
        QVERIFY(waitIdle(panel));
        QCOMPARE(panel.location(), Location::local(m_tmp.path()));
        QCOMPARE(currentName(panel), QStringLiteral("alpha")); // came from there

        // History
        QVERIFY(panel.canGoBack());
        panel.goBack();
        QVERIFY(waitIdle(panel));
        QCOMPARE(panel.location(), Location::local(m_tmp.path() + QStringLiteral("/alpha")));
        panel.goForward();
        QVERIFY(waitIdle(panel));
        QCOMPARE(panel.location(), Location::local(m_tmp.path()));
    }

    void insertSpaceAndArrowSelection()
    {
        PanelWidget panel(&m_registry);
        panel.show();
        panel.setLocation(Location::local(m_tmp.path()));
        QVERIFY(waitIdle(panel));
        setCurrent(panel, QStringLiteral("one.txt"));

        QTest::keyClick(panel.view(), Qt::Key_Insert); // select one.txt, move to next
        QCOMPARE(panel.selectedEntries().size(), 1);
        QCOMPARE(panel.selectedEntries().first().name, QStringLiteral("one.txt"));
        QCOMPARE(currentName(panel), QStringLiteral("three.txt"));
        QTest::keyClick(panel.view(), Qt::Key_Space); // toggle in place
        QCOMPARE(panel.selectedEntries().size(), 2);
        QCOMPARE(currentName(panel), QStringLiteral("three.txt"));
        QTest::keyClick(panel.view(), Qt::Key_Space);
        QCOMPARE(panel.selectedEntries().size(), 1);

        // Arrows select the row they move to (and only it), like a click; Shift extends.
        QTest::keyClick(panel.view(), Qt::Key_Down);
        QCOMPARE(currentName(panel), QStringLiteral("two.txt"));
        QCOMPARE(panel.selectedEntries().size(), 1);
        QCOMPARE(panel.selectedEntries().first().name, QStringLiteral("two.txt"));
        QTest::keyClick(panel.view(), Qt::Key_Up, Qt::ShiftModifier);
        QCOMPARE(panel.selectedEntries().size(), 2);
        QTest::keyClick(panel.view(), Qt::Key_Up);
        QCOMPARE(panel.selectedEntries().size(), 1);
        QCOMPARE(panel.selectedEntries().first().name, QStringLiteral("one.txt"));

        // On "..", nothing is selected (it never is), so nothing is a target.
        setCurrent(panel, QStringLiteral("alpha"));
        while (currentName(panel) != u"..")
            QTest::keyClick(panel.view(), Qt::Key_Up);
        QVERIFY(panel.selectedEntries().isEmpty());
        QVERIFY(panel.targetEntries().isEmpty());
    }

    void parentRowNeverSelected()
    {
        PanelWidget panel(&m_registry);
        panel.show();
        panel.setLocation(Location::local(m_tmp.path()));
        QVERIFY(waitIdle(panel));
        panel.selectAll();
        const EntryList sel = panel.selectedEntries();
        QCOMPARE(sel.size(), 5); // alpha, beta, 3 files; no ".."
        for (const Entry& e : sel)
            QVERIFY(e.name != u"..");
        setCurrent(panel, QStringLiteral(".."));
        panel.deselectAll();
        QVERIFY(panel.targetEntries().isEmpty());
        panel.invertSelection();
        QCOMPARE(panel.selectedEntries().size(), 5);
    }

    void tabRequestsPanelSwitch()
    {
        PanelWidget panel(&m_registry);
        panel.show();
        QSignalSpy spy(&panel, &PanelWidget::switchPanelRequested);
        QTest::keyClick(panel.view(), Qt::Key_Tab);
        QCOMPARE(spy.size(), 1);
    }

    void openFileEmitsSignal()
    {
        PanelWidget panel(&m_registry);
        panel.show();
        panel.setLocation(Location::local(m_tmp.path()));
        QVERIFY(waitIdle(panel));
        QSignalSpy spy(&panel, &PanelWidget::openFileRequested);
        setCurrent(panel, QStringLiteral("two.txt"));
        QTest::keyClick(panel.view(), Qt::Key_Return);
        QCOMPARE(spy.size(), 1);
        QCOMPARE(spy.first().first().value<Entry>().name, QStringLiteral("two.txt"));
    }

    void badLocationShowsErrorAndStays()
    {
        PanelWidget panel(&m_registry);
        panel.show();
        panel.setLocation(Location::local(m_tmp.path()));
        QVERIFY(waitIdle(panel));
        panel.setLocation(Location::local(m_tmp.path() + QStringLiteral("/missing")));
        QVERIFY(waitIdle(panel));
        QCOMPARE(panel.location(), Location::local(m_tmp.path()));
    }

    // A narrow panel with many columns keeps the Name column readable; the others shrink and
    // return to their usual widths when the panel is wide again.
    void columnsLeaveRoomForNames()
    {
        PanelWidget panel(&m_registry);
        panel.resize(1600, 400);
        panel.show();
        panel.setLocation(Location::local(m_tmp.path()));
        QVERIFY(waitIdle(panel));
        QHeaderView* header = panel.view()->header();
        for (int c : {EntryListModel::StorageClassColumn, EntryListModel::CompareColumn})
            panel.view()->setColumnHidden(c, false);
        const auto widths = [&] {
            QList<int> w;
            for (int c : {EntryListModel::SizeColumn, EntryListModel::ModifiedColumn, EntryListModel::TypeColumn})
                w << header->sectionSize(c);
            return w;
        };
        QTRY_COMPARE(widths(), (QList<int>{90, 130, 150}));

        // Too narrow for the usual widths (600 px besides Name), wide enough for the minimums.
        panel.resize(800, 400);
        QTRY_VERIFY(header->sectionSize(EntryListModel::TypeColumn) < 150);
        QVERIFY(header->sectionSize(EntryListModel::NameColumn) >= panel.view()->viewport()->width() / 3 - 2);
        // Times stay whole (or the column keeps its usual width, if they never fitted).
        QVERIFY(header->sectionSize(EntryListModel::ModifiedColumn)
                >= qMin(130, header->fontMetrics().horizontalAdvance(QStringLiteral("2026-12-31 23:59"))));

        panel.resize(1600, 400);
        QTRY_COMPARE(widths(), (QList<int>{90, 130, 150}));

        // The usual widths are saved, not the narrowed ones.
        panel.resize(640, 400);
        QTRY_VERIFY(header->sectionSize(EntryListModel::TypeColumn) < 150);
        QSettings settings(m_tmp.filePath(QStringLiteral("panel.ini")), QSettings::IniFormat);
        panel.saveState(settings);
        QCOMPARE(settings.value(QStringLiteral("columnWidths")).toList().value(EntryListModel::TypeColumn).toInt(), 150);
    }
};

QTEST_MAIN(TestPanel)
#include "tst_panel.moc"
