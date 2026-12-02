// Performance checks for large listings (task 11.2): a synthetic S3-like provider serves
// one folder with many objects, and a real PanelWidget (model, sort proxy, view) shows it.
//
// The default size keeps the regular test run fast; for the full benchmark run
//   S3FM_PERF_ENTRIES=100000 build/ci/tests/perf/tst_perf_listing
// With S3FM_PERF_S3_LISTING=1 and the S3 test endpoint configured (scripts/dev-minio.sh env),
// the same number of objects is also listed from the server, through the SDK. They are
// uploaded once under "perf-listing-<n>/" and kept there for later runs.
// Timings are printed, not asserted (they depend on the machine); the test checks that the
// panel ends up with the right rows, and with S3FM_PERF_STRICT=1 that no step takes longer
// than its budget.

#include "common/S3TestEnv.h"
#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "models/EntrySortProxy.h"
#include "perf/PerfUtil.h"
#include "providers/s3/AwsSdk.h"
#include "providers/s3/S3Provider.h"
#include "providers/s3/S3Session.h"
#include "ui/panel/PanelView.h"
#include "ui/panel/PanelWidget.h"

#include <QElapsedTimer>
#include <QHeaderView>
#include <QLineEdit>
#include <QScrollBar>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QTest>

#include <atomic>
#include <thread>
#include <vector>

using namespace s3fm;
using namespace s3fm::perf;

namespace {

// One bucket "big" with `files` objects and `folders` prefixes directly in it, built
// like S3Provider::listObjects() builds them (separate name and key strings, shared
// connection and bucket strings). Listing is O(page size), like a real server.
class SyntheticProvider : public Provider
{
public:
    SyntheticProvider(QString connection, int files, int folders)
        : m_connection(std::move(connection)), m_files(files), m_folders(folders)
    {
    }

    int pageSize = 1000;
    std::atomic<int> generation{0}; // changes ~1% of the objects per step (see entryAt())
    std::atomic<int> listCalls{0};

    int total() const { return m_folders + m_files; }

    Capabilities capabilities(const Location& l) const override
    {
        if (l.bucket().isEmpty())
            return Capability::None;
        return Capability::Read | Capability::Write | Capability::Remove | Capability::ImplicitDirectories;
    }

    Result<ListPage> list(const Location& dir, const QString& token, OperationContext& ctx) override
    {
        ++listCalls;
        if (ctx.isCancelled())
            return Error::cancelled();
        ListPage page;
        if (dir.bucket().isEmpty()) {
            Entry e;
            e.name = m_bucket;
            e.type = Entry::Type::Bucket;
            e.location = Location::s3(m_connection, m_bucket);
            page.entries.push_back(e);
            return page;
        }
        if (!dir.key().isEmpty())
            return page; // folders are empty
        const int start = token.isEmpty() ? 0 : token.toInt();
        const int end = qMin(start + pageSize, total());
        const int gen = generation;
        page.entries.reserve(end - start);
        for (int i = start; i < end; ++i) {
            if (auto e = entryAt(i, gen))
                page.entries.push_back(std::move(*e));
        }
        if (end < total())
            page.nextPageToken = QString::number(end);
        return page;
    }

    Result<Entry> stat(const Location& l, OperationContext&) override
    {
        Entry e;
        e.location = l;
        e.name = l.name();
        e.type = l.key().isEmpty() ? Entry::Type::Bucket : Entry::Type::Directory;
        return e;
    }
    VoidResult makeDirectory(const Location&, OperationContext&) override { return unsupported(); }
    VoidResult remove(const EntryList&, OperationContext&) override { return unsupported(); }
    VoidResult rename(const Location&, const Location&, OperationContext&) override { return unsupported(); }
    VoidResult copy(const Location&, const Location&, OperationContext&) override { return unsupported(); }
    VoidResult download(const Location&, const QString&, OperationContext&) override { return unsupported(); }
    VoidResult upload(const QString&, const Location&, OperationContext&) override { return unsupported(); }

private:
    static VoidResult unsupported()
    {
        return Error::make(ErrorCode::Unsupported, QStringLiteral("read-only"));
    }

    // Entry i in listing order (folders first, like CommonPrefixes before Contents).
    // From generation g on, objects with i % 100 == g % 100 change size and those with
    // i % 100 == (g + 50) % 100 are missing; with g > 0, extra objects are added.
    std::optional<Entry> entryAt(int i, int gen) const
    {
        Entry e;
        if (i < m_folders) {
            e.name = QStringLiteral("folder-%1").arg(i, 4, 10, QChar(u'0'));
            e.type = Entry::Type::Directory;
            e.location = Location::s3(m_connection, m_bucket, e.name + u'/');
            return e;
        }
        const int f = i - m_folders;
        if (gen > 0 && f % 100 == (gen + 50) % 100)
            return std::nullopt;
        static const char* const kinds[] = {"IMG_%1.jpg", "report-%1.pdf", "data_%1.csv", "log.%1.gz",
                                            "Track %1.mp3"};
        e.name = QString::fromLatin1(kinds[f % 5]).arg(f, 6, 10, QChar(u'0'));
        e.location = Location::s3(m_connection, m_bucket, e.name);
        e.size = qint64(f) * 7919 % 50'000'000 + (gen > 0 && f % 100 == gen % 100 ? gen : 0);
        e.modified = QDateTime(QDate(2024, 1, 1), QTime(0, 0), QTimeZone::UTC).addSecs(qint64(f) * 37);
        e.etag = QString::number(quint64(f) * 0x9E3779B97F4A7C15ULL, 16).rightJustified(32, u'0');
        e.storageClass = QStringLiteral("STANDARD"); // static data, shared like S3Provider's names
        return e;
    }

    QString m_connection;
    QString m_bucket = QStringLiteral("big");
    int m_files;
    int m_folders;
};

} // namespace

class TestPerfListing : public QObject
{
    Q_OBJECT

private:
    const int m_files = qEnvironmentVariableIntValue("S3FM_PERF_ENTRIES") > 0
                            ? qEnvironmentVariableIntValue("S3FM_PERF_ENTRIES")
                            : 10000;
    const int m_folders = 200;
    ProviderRegistry m_registry;
    std::shared_ptr<SyntheticProvider> m_provider;
    std::unique_ptr<AwsSdkGuard> m_sdk;
    test::S3TestEnv m_env;
    std::shared_ptr<S3Provider> m_s3;
    Report m_report{QStringLiteral("listing, %1 objects").arg(m_files)};

    // Waits in an event loop that wakes up on each page (QTest::qWaitFor sleeps 10 ms between
    // checks, which would add a second per 100 pages).
    static bool waitIdle(PanelWidget& panel, int timeoutMs = 120000)
    {
        QSignalSpy spy(panel.model(), &EntryListModel::loadingChanged);
        QElapsedTimer t;
        t.start();
        while (panel.model()->isLoading() && t.elapsed() < timeoutMs)
            spy.wait(int(timeoutMs - t.elapsed()));
        return !panel.model()->isLoading();
    }

    Location bucket() const { return Location::s3(QStringLiteral("perf"), QStringLiteral("big")); }

    // Budgets for 100k objects (scaled linearly), Release build, with S3FM_PERF_STRICT=1.
    double budget(double msFor100k) const { return msFor100k * qMax(1.0, m_files / 100000.0); }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        m_sdk = std::make_unique<AwsSdkGuard>();
        m_provider = std::make_shared<SyntheticProvider>(QStringLiteral("perf"), m_files, m_folders);
        if (m_env.available()) {
            const QString secret = m_env.secretKey;
            auto session = std::make_shared<S3Session>(m_env.profile(QStringLiteral("it")), [secret] {
                return Result<ConnectionSecret>(ConnectionSecret{secret, {}});
            });
            m_s3 = std::make_shared<S3Provider>(session);
            m_s3->setCacheTtlMs(0);
        }
        m_registry.setS3Factory([this](const QString& id) -> std::shared_ptr<Provider> {
            if (id == u"perf")
                return m_provider;
            if (id == u"it")
                return m_s3;
            return nullptr;
        });
    }

    void cleanupTestCase()
    {
        m_registry.clear();
        m_s3.reset();
        m_sdk.reset();
        m_report.print();
    }

    void bigFolder()
    {
        const qint64 heapBefore = heapInUse();
        auto panel = std::make_unique<PanelWidget>(&m_registry);
        panel->resize(900, 700);
        panel->show();
        QVERIFY(QTest::qWaitForWindowExposed(panel.get()));
        panel->model()->setAutoLoadLimit(INT_MAX);
        const int expectedRows = 1 + m_folders + m_files; // with ".."

        // Load the whole folder (sorted by name, as the panel starts).
        QElapsedTimer t;
        t.start();
        panel->setLocation(bucket());
        QVERIFY(waitIdle(*panel));
        m_report.add(QStringLiteral("load + sort by name"), t.elapsed(), budget(4000));
        QCOMPARE(panel->proxy()->rowCount(), expectedRows);
        const qint64 heapLoaded = heapInUse();
        m_report.addMemory(QStringLiteral("heap per entry (model + proxy + view)"),
                           double(heapLoaded - heapBefore) / (m_files + m_folders), 1200);

        auto* view = panel->view();
        auto timeStep = [&](const QString& name, double budgetMs, const std::function<void()>& step) {
            QElapsedTimer st;
            st.start();
            step();
            QCoreApplication::processEvents();
            m_report.add(name, st.elapsed(), budget(budgetMs));
        };

        timeStep(QStringLiteral("sort by size"), 1500,
                 [&] { view->sortByColumn(EntryListModel::SizeColumn, Qt::DescendingOrder); });
        timeStep(QStringLiteral("sort by modified"), 1500,
                 [&] { view->sortByColumn(EntryListModel::ModifiedColumn, Qt::AscendingOrder); });
        timeStep(QStringLiteral("sort by type"), 3000,
                 [&] { view->sortByColumn(EntryListModel::TypeColumn, Qt::AscendingOrder); });
        timeStep(QStringLiteral("sort by name (descending)"), 3000,
                 [&] { view->sortByColumn(EntryListModel::NameColumn, Qt::DescendingOrder); });
        QCOMPARE(panel->proxy()->index(0, 0).data(EntryListModel::IsParentRole).toBool(), true);
        view->sortByColumn(EntryListModel::NameColumn, Qt::AscendingOrder);

        timeStep(QStringLiteral("scroll to end and back"), 300, [&] {
            view->scrollToBottom();
            QCoreApplication::processEvents();
            view->scrollToTop();
        });
        timeStep(QStringLiteral("End key + Home key"), 300, [&] {
            QTest::keyClick(view, Qt::Key_End);
            QTest::keyClick(view, Qt::Key_Home);
        });

        timeStep(QStringLiteral("select all"), 500, [&] { panel->selectAll(); });
        QCOMPARE(panel->selectedEntries().size(), m_files + m_folders);
        timeStep(QStringLiteral("invert selection"), 500, [&] { panel->invertSelection(); });
        QCOMPARE(panel->selectedEntries().size(), 0);

        const int presses = 50;
        view->selectionModel()->setCurrentIndex(panel->proxy()->index(1, 0), QItemSelectionModel::NoUpdate);
        timeStep(QStringLiteral("Insert key x%1").arg(presses), 500, [&] {
            for (int i = 0; i < presses; ++i)
                QTest::keyClick(view, Qt::Key_Insert);
        });
        QCOMPARE(panel->selectedEntries().size(), presses);
        panel->deselectAll();

        timeStep(QStringLiteral("quick filter \"_00012\""), 1000,
                 [&] { panel->proxy()->setQuickFilter(QStringLiteral("_00012")); });
        QVERIFY(panel->proxy()->rowCount() < expectedRows);
        timeStep(QStringLiteral("quick filter cleared"), 2000, [&] { panel->proxy()->setQuickFilter({}); });
        QCOMPARE(panel->proxy()->rowCount(), expectedRows);

        // Refresh without changes, then with ~1% changed and ~1% removed objects.
        timeStep(QStringLiteral("refresh, nothing changed"), 2000, [&] {
            panel->refresh();
            QVERIFY(waitIdle(*panel));
        });
        QCOMPARE(panel->proxy()->rowCount(), expectedRows);
        ++m_provider->generation;
        timeStep(QStringLiteral("refresh, 1% changed + 1% removed"), 2000, [&] {
            panel->refresh();
            QVERIFY(waitIdle(*panel));
        });
        QCOMPARE(panel->proxy()->rowCount(), expectedRows - m_files / 100);

        // Leaving the folder frees the rows.
        timeStep(QStringLiteral("navigate to a small folder"), 500, [&] {
            panel->setLocation(bucket().child(QStringLiteral("folder-0000"), true));
            QVERIFY(waitIdle(*panel));
        });
        QCOMPARE(panel->proxy()->rowCount(), 1);
        const qint64 heapLeft = heapInUse();
        m_report.addMemory(QStringLiteral("heap kept after leaving (per entry)"),
                           double(heapLeft - heapBefore) / (m_files + m_folders), 150);

        // A second visit must not keep more (no leak per listing).
        panel->setLocation(bucket());
        QVERIFY(waitIdle(*panel));
        QCOMPARE(panel->proxy()->rowCount(), expectedRows - m_files / 100);
        panel->setLocation(bucket().child(QStringLiteral("folder-0000"), true));
        QVERIFY(waitIdle(*panel));
        m_report.addMemory(QStringLiteral("heap growth after a second visit (per entry)"),
                           double(heapInUse() - heapLeft) / (m_files + m_folders), 10);
        panel.reset();
        m_report.addMemory(QStringLiteral("heap kept after closing the panel (per entry)"),
                           double(heapInUse() - heapBefore) / (m_files + m_folders), 50);

        if (strict())
            QVERIFY2(m_report.withinBudget(), "a step exceeded its budget (see the report)");
    }

    void s3Folder()
    {
        S3FM_REQUIRE_S3(m_env);
        if (qEnvironmentVariableIntValue("S3FM_PERF_S3_LISTING") == 0)
            QSKIP("S3FM_PERF_S3_LISTING not set");
        const Location dir =
            Location::s3(QStringLiteral("it"), m_env.bucket, QStringLiteral("perf-listing-%1/").arg(m_files));
        auto key = [&](int i) { return dir.key() + QStringLiteral("obj-%1.dat").arg(i, 7, 10, QChar(u'0')); };

        // Upload what is missing (first run only).
        OperationContext ctx;
        auto existing = m_s3->listAll(dir, ctx);
        QVERIFY2(existing, existing ? "" : qPrintable(existing.error().toString()));
        if (existing->size() < m_files) {
            QSet<QString> have;
            for (const Entry& e : std::as_const(*existing))
                have.insert(e.location.key());
            QList<int> missing;
            for (int i = 0; i < m_files; ++i) {
                if (!have.contains(key(i)))
                    missing.push_back(i);
            }
            QTemporaryFile file;
            QVERIFY(file.open());
            file.write("x");
            file.flush();
            std::atomic<int> next{0};
            std::atomic<int> failed{0};
            std::vector<std::thread> threads;
            threads.reserve(32);
            for (int t = 0; t < 32; ++t) {
                threads.emplace_back([&] {
                    OperationContext uctx;
                    for (int n = next++; n < missing.size(); n = next++) {
                        if (!m_s3->upload(file.fileName(),
                                          Location::s3(dir.connectionId(), dir.bucket(), key(missing[n])),
                                          uctx))
                            ++failed;
                    }
                });
            }
            for (std::thread& t : threads)
                t.join();
            QCOMPARE(failed.load(), 0);
            qInfo("uploaded %d objects to %s", int(missing.size()), qPrintable(dir.displayString()));
        }

        QElapsedTimer t;
        t.start();
        auto all = m_s3->listAll(dir, ctx);
        QVERIFY(all);
        QCOMPARE(all->size(), m_files);
        m_report.add(QStringLiteral("S3 endpoint: list all pages (SDK only)"), double(t.elapsed()),
                     budget(20000));

        const qint64 heapBefore = heapInUse();
        auto panel = std::make_unique<PanelWidget>(&m_registry);
        panel->resize(900, 700);
        panel->show();
        QVERIFY(QTest::qWaitForWindowExposed(panel.get()));
        panel->model()->setAutoLoadLimit(INT_MAX);
        t.start();
        panel->setLocation(dir);
        QVERIFY(waitIdle(*panel, 600000));
        m_report.add(QStringLiteral("S3 endpoint: load into the panel"), double(t.elapsed()), budget(25000));
        QCOMPARE(panel->proxy()->rowCount(), 1 + m_files);
        m_report.addMemory(QStringLiteral("S3 endpoint: heap per entry"),
                           double(heapInUse() - heapBefore) / m_files, 1200);
    }
};

QTEST_MAIN(TestPerfListing)
#include "tst_perf_listing.moc"
