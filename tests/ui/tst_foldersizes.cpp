// Folder sizes on demand in a panel (task 10.6): Space on a folder, the "Calculate Folder
// Sizes" action, running totals, sorting, status line, errors, cancelling and clearing.

#include "common/MemoryProvider.h"
#include "core/Format.h"
#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "models/EntrySortProxy.h"
#include "providers/local/LocalProvider.h"
#include "transfer/TransferJob.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/panel/PanelView.h"
#include "ui/panel/PanelWidget.h"

#include <QAction>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

using namespace s3fm;
using test::MemoryProvider;

namespace {

// Listings take a while (so counting can be watched and stopped); "bad/" cannot be listed.
class SlowProvider : public MemoryProvider
{
public:
    using MemoryProvider::MemoryProvider;
    std::atomic<int> delayMs{20};
    Capabilities capabilities(const Location& l) const override
    {
        return MemoryProvider::capabilities(l) | Capability::ImplicitDirectories;
    }
    Result<ListPage> list(const Location& dir, const QString& token, OperationContext& ctx) override
    {
        if (dir.key().startsWith(u"bad/"))
            return Error::make(ErrorCode::AccessDenied, QStringLiteral("Access Denied"));
        for (int waited = 0; waited < delayMs; waited += 5) {
            if (ctx.isCancelled())
                return Error::cancelled();
            QThread::msleep(5);
        }
        return MemoryProvider::list(dir, token, ctx);
    }
};

void writeFile(const QString& path, qint64 size)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(QByteArray(size, 'x'));
}

} // namespace

class TestFolderSizes : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    ProviderRegistry m_registry;
    std::shared_ptr<SlowProvider> m_slow;

    QString root() const { return m_tmp.path() + QStringLiteral("/root"); }

    static bool waitIdle(PanelWidget& panel)
    {
        return QTest::qWaitFor(
            [&] { return !panel.model()->isLoading() && !panel.isCalculatingFolderSizes(); }, 10000);
    }

    static QModelIndex rowOf(PanelWidget& panel, const QString& name, int column = EntryListModel::NameColumn)
    {
        for (int r = 0; r < panel.proxy()->rowCount(); ++r) {
            const QModelIndex idx = panel.proxy()->index(r, EntryListModel::NameColumn);
            if (idx.data().toString() == name)
                return idx.siblingAtColumn(column);
        }
        return {};
    }

    static QString sizeText(PanelWidget& panel, const QString& name)
    {
        return rowOf(panel, name, EntryListModel::SizeColumn).data().toString();
    }

    static void setCurrent(PanelWidget& panel, const QString& name)
    {
        const QModelIndex idx = rowOf(panel, name);
        QVERIFY2(idx.isValid(), qPrintable(name));
        panel.view()->selectionModel()->setCurrentIndex(idx, QItemSelectionModel::NoUpdate);
    }

    static QString status(PanelWidget& panel)
    {
        return panel.findChild<QLabel*>(QStringLiteral("status"))->text();
    }

    static QStringList order(PanelWidget& panel)
    {
        QStringList out;
        for (int r = 0; r < panel.proxy()->rowCount(); ++r)
            out.push_back(panel.proxy()->index(r, 0).data().toString());
        return out;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_tmp.isValid());
        QStandardPaths::setTestModeEnabled(true);
        qRegisterMetaType<TransferJob*>();
        QCoreApplication::setOrganizationName(QStringLiteral("s3fm-tests"));
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        m_slow = std::make_shared<SlowProvider>(QStringLiteral("slow"));
        m_slow->addBucket(QStringLiteral("b"));
        for (int i = 0; i < 12; ++i)
            for (int j = 0; j < 5; ++j)
                m_slow->put(QStringLiteral("b"), QStringLiteral("d%1/sub/f%2").arg(i, 2, 10, QChar(u'0')).arg(j),
                            QByteArray(10, 'x'));
        m_slow->put(QStringLiteral("b"), QStringLiteral("bad/x"), "x");
        m_registry.setS3Factory([this](const QString& id) -> std::shared_ptr<Provider> {
            return id == u"slow" ? m_slow : nullptr;
        });
    }

    void init()
    {
        QDir(root()).removeRecursively();
        writeFile(root() + QStringLiteral("/small/a"), 100);
        writeFile(root() + QStringLiteral("/big/a"), 3000);
        writeFile(root() + QStringLiteral("/big/deep/b"), 4000);
        writeFile(root() + QStringLiteral("/mid/.hidden"), 500);
        QVERIFY(QDir().mkpath(root() + QStringLiteral("/empty")));
        writeFile(root() + QStringLiteral("/file.txt"), 42);
        m_slow->delayMs = 20;
    }

    void spaceCountsFolder()
    {
        PanelWidget panel(&m_registry);
        panel.setLocation(Location::local(root()));
        QVERIFY(waitIdle(panel));
        QCOMPARE(sizeText(panel, QStringLiteral("big")), EntryListModel::tr("<DIR>"));
        QVERIFY(rowOf(panel, QStringLiteral("big"), EntryListModel::SizeColumn)
                    .data(Qt::ToolTipRole)
                    .toString()
                    .contains(QStringLiteral("Space")));

        panel.view()->setFocus();
        setCurrent(panel, QStringLiteral("big"));
        QTest::keyClick(panel.view(), Qt::Key_Space);
        // Space still selects (in place).
        QCOMPARE(panel.selectedEntries().size(), 1);
        QCOMPARE(panel.view()->currentIndex().data().toString(), QStringLiteral("big"));
        QVERIFY(waitIdle(panel));
        QCOMPARE(sizeText(panel, QStringLiteral("big")), formatSize(7000));
        const QString tip =
            rowOf(panel, QStringLiteral("big"), EntryListModel::SizeColumn).data(Qt::ToolTipRole).toString();
        QVERIFY2(tip.contains(QStringLiteral("7,000")) || tip.contains(QStringLiteral("7000")), qPrintable(tip));
        QVERIFY2(tip.contains(QStringLiteral("2 file")), qPrintable(tip));
        QVERIFY2(tip.contains(QStringLiteral("1 subfolder")), qPrintable(tip));
        // The selection total includes the folder.
        QVERIFY2(status(panel).contains(formatSize(7000)), qPrintable(status(panel)));
        // Others are untouched.
        QCOMPARE(sizeText(panel, QStringLiteral("small")), EntryListModel::tr("<DIR>"));

        // Space again deselects and does not count again.
        QSignalSpy changed(panel.model(), &EntryListModel::folderSizesChanged);
        QTest::keyClick(panel.view(), Qt::Key_Space);
        QVERIFY(panel.selectedEntries().isEmpty());
        QVERIFY(!panel.isCalculatingFolderSizes());
        QCOMPARE(changed.count(), 0);

        // Space on a file only selects; hidden files count.
        setCurrent(panel, QStringLiteral("file.txt"));
        QTest::keyClick(panel.view(), Qt::Key_Space);
        QVERIFY(!panel.isCalculatingFolderSizes());
        setCurrent(panel, QStringLiteral("mid"));
        QTest::keyClick(panel.view(), Qt::Key_Space);
        QVERIFY(waitIdle(panel));
        QCOMPARE(sizeText(panel, QStringLiteral("mid")), formatSize(500));
        QVERIFY2(status(panel).contains(formatSize(542)), qPrintable(status(panel)));
    }

    void calculateAllSortAndClear()
    {
        PanelWidget panel(&m_registry);
        panel.setLocation(Location::local(root()));
        QVERIFY(waitIdle(panel));

        // A selection limits counting to the selected folders.
        setCurrent(panel, QStringLiteral("small"));
        panel.view()->toggleCurrentSelection(false);
        setCurrent(panel, QStringLiteral("file.txt"));
        panel.view()->toggleCurrentSelection(false);
        QCOMPARE(panel.calculateFolderSizes(), 1);
        QVERIFY(waitIdle(panel));
        QCOMPARE(sizeText(panel, QStringLiteral("small")), formatSize(100));
        QCOMPARE(sizeText(panel, QStringLiteral("big")), EntryListModel::tr("<DIR>"));

        // Nothing selected: every folder (".." and files are skipped, counted ones too).
        panel.deselectAll();
        QCOMPARE(panel.calculateFolderSizes(), 3);
        QVERIFY(waitIdle(panel));
        QCOMPARE(sizeText(panel, QStringLiteral("big")), formatSize(7000));
        QCOMPARE(sizeText(panel, QStringLiteral("empty")), formatSize(0));
        QCOMPARE(panel.calculateFolderSizes(), 0);
        // Without a selection the totals include the folders.
        QVERIFY2(status(panel).contains(formatSize(7000 + 100 + 500 + 42)), qPrintable(status(panel)));

        // Sorting by size orders folders by their totals (still above files).
        panel.view()->sortByColumn(EntryListModel::SizeColumn, Qt::DescendingOrder);
        QCOMPARE(order(panel), QStringList({QStringLiteral(".."), QStringLiteral("big"), QStringLiteral("mid"),
                                            QStringLiteral("small"), QStringLiteral("empty"),
                                            QStringLiteral("file.txt")}));
        panel.view()->sortByColumn(EntryListModel::NameColumn, Qt::AscendingOrder);

        // An explicit refresh forgets them (contents may have changed).
        panel.refresh();
        QVERIFY(waitIdle(panel));
        QCOMPARE(sizeText(panel, QStringLiteral("big")), EntryListModel::tr("<DIR>"));

        // So does leaving the folder.
        QCOMPARE(panel.calculateFolderSizes(false), 0); // current is file.txt
        setCurrent(panel, QStringLiteral("big"));
        QCOMPARE(panel.calculateFolderSizes(false), 1);
        QVERIFY(waitIdle(panel));
        panel.setLocation(Location::local(root() + QStringLiteral("/big")));
        QVERIFY(waitIdle(panel));
        panel.goUp();
        QVERIFY(waitIdle(panel));
        QCOMPARE(sizeText(panel, QStringLiteral("big")), EntryListModel::tr("<DIR>"));
    }

    void runningTotalsAndCancel()
    {
        m_slow->delayMs = 50;
        PanelWidget panel(&m_registry);
        panel.setLocation(m_slow->loc(QStringLiteral("b")));
        QVERIFY(waitIdle(panel));
        QSignalSpy changed(panel.model(), &EntryListModel::folderSizesChanged);
        QCOMPARE(panel.calculateFolderSizes(), 13); // d00..d11 and bad
        QVERIFY(panel.isCalculatingFolderSizes());
        QVERIFY2(status(panel).contains(QStringLiteral("calculating")), qPrintable(status(panel)));
        // A few run at once; the others wait.
        QCOMPARE(sizeText(panel, QStringLiteral("d11")), QStringLiteral("…"));
        QVERIFY(QTest::qWaitFor([&] { return sizeText(panel, QStringLiteral("d00")) == formatSize(50); }, 10000));
        QVERIFY(panel.isCalculatingFolderSizes());

        // Esc stops everything that is still running or waiting.
        panel.view()->setFocus();
        QTest::keyClick(panel.view(), Qt::Key_Escape);
        QVERIFY(!panel.isCalculatingFolderSizes());
        QCOMPARE(sizeText(panel, QStringLiteral("d00")), formatSize(50)); // finished ones stay
        QCOMPARE(sizeText(panel, QStringLiteral("d11")), EntryListModel::tr("<DIR>"));
        QVERIFY(!status(panel).contains(QStringLiteral("calculating")));
        QTest::qWait(100); // cancelled runs report back and are ignored
        QCOMPARE(sizeText(panel, QStringLiteral("d11")), EntryListModel::tr("<DIR>"));

        // Counting again picks up what is left.
        QVERIFY(changed.count() >= 2);
        m_slow->delayMs = 0;
        QVERIFY(panel.calculateFolderSizes() > 0);
        QVERIFY(waitIdle(panel));
        QCOMPARE(sizeText(panel, QStringLiteral("d11")), formatSize(50));
        // An unreadable folder shows an error with the reason.
        QCOMPARE(sizeText(panel, QStringLiteral("bad")), EntryListModel::tr("<ERROR>"));
        QVERIFY(rowOf(panel, QStringLiteral("bad"), EntryListModel::SizeColumn)
                    .data(Qt::ToolTipRole)
                    .toString()
                    .contains(QStringLiteral("Access Denied")));
        // A failed one can be tried again.
        QCOMPARE(panel.calculateFolderSizes(), 1);
        QVERIFY(waitIdle(panel));
    }

    void runningTotalsShown()
    {
        auto big = std::make_shared<SlowProvider>(QStringLiteral("big"));
        big->addBucket(QStringLiteral("b"));
        big->pageSize = 50;
        big->delayMs = 30;
        for (int i = 0; i < 2000; ++i)
            big->put(QStringLiteral("b"), QStringLiteral("all/f%1").arg(i), QByteArray(1024, 'x'));
        ProviderRegistry registry;
        registry.setS3Factory([big](const QString&) -> std::shared_ptr<Provider> { return big; });
        PanelWidget panel(&registry);
        panel.setLocation(big->loc(QStringLiteral("b")));
        QVERIFY(waitIdle(panel));
        setCurrent(panel, QStringLiteral("all"));
        QCOMPARE(panel.calculateFolderSizes(false), 1);
        // Some time later the size column shows a partial total with an ellipsis.
        QVERIFY(QTest::qWaitFor(
            [&] {
                const QString t = sizeText(panel, QStringLiteral("all"));
                return t.endsWith(u'…') && t != formatSize(0) + u'…' && t.size() > 1;
            },
            10000));
        QVERIFY(panel.isCalculatingFolderSizes());
        panel.cancelFolderSizes();
        QCOMPARE(sizeText(panel, QStringLiteral("all")), EntryListModel::tr("<DIR>"));
    }

    void searchResultsAndWindowAction()
    {
        MainWindow window(&m_registry);
        PanelWidget* panel = window.activePanel();
        panel->setLocation(Location::local(root()));
        QVERIFY(waitIdle(*panel));
        QAction* action = window.action(QStringLiteral("folderSizes"));
        QVERIFY(action);
        QVERIFY(action->shortcuts().contains(QKeySequence(Qt::ALT | Qt::SHIFT | Qt::Key_Return)));
        action->trigger();
        QVERIFY(waitIdle(*panel));
        QCOMPARE(sizeText(*panel, QStringLiteral("big")), formatSize(7000));

        // Folders in search results (shown by relative path) can be counted too.
        SearchCriteria c;
        c.pattern = QStringLiteral("deep");
        panel->startSearch(Location::local(root()), c);
        QVERIFY(QTest::qWaitFor([&] { return !panel->isSearching(); }, 10000));
        QCOMPARE(sizeText(*panel, QStringLiteral("big/deep")), EntryListModel::tr("<DIR>"));
        action->trigger();
        QVERIFY(waitIdle(*panel));
        QCOMPARE(sizeText(*panel, QStringLiteral("big/deep")), formatSize(4000));
    }
};

QTEST_MAIN(TestFolderSizes)
#include "tst_foldersizes.moc"
