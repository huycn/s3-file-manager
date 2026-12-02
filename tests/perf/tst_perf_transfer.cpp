// Performance checks for jobs with many small files (task 11.2): a folder of local files
// uploaded through the TransferQueue (persisted, like in the app)
//   * to an in-memory S3-like provider, optionally with a simulated round-trip time, to
//     measure the engine's own per-file cost and the number of requests per file;
//   * to the S3 test endpoint (MinIO), when S3FM_TEST_ENDPOINT is set.
// Plus restoring a persisted job with that many tasks.
//
// The default size keeps the regular test run fast; for the full benchmark run
//   S3FM_PERF_FILES=10000 build/ci/tests/perf/tst_perf_transfer
// (S3FM_PERF_RTT_MS sets the simulated round trip, default 2 ms; S3FM_PERF_FILES_PER_JOB the
// "files in parallel" setting, default the app's.) Timings are printed;
// with S3FM_PERF_STRICT=1 they are also checked against budgets.

#include "common/S3TestEnv.h"
#include "core/ProviderRegistry.h"
#include "perf/PerfUtil.h"
#include "providers/local/LocalProvider.h"
#include "providers/s3/AwsSdk.h"
#include "providers/s3/S3Provider.h"
#include "providers/s3/S3Session.h"
#include "transfer/TransferJob.h"
#include "transfer/TransferQueue.h"
#include "transfer/TransferStore.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>
#include <QUuid>

#include <atomic>
#include <limits>

using namespace s3fm;
using namespace s3fm::perf;

namespace {

// S3-like destination that keeps only key -> size. Every call costs one simulated round trip.
class SinkProvider : public Provider
{
public:
    SinkProvider(QString connection, int rttMs) : m_connection(std::move(connection)), m_rttMs(rttMs) {}

    std::atomic<int> requests{0};
    std::atomic<int> uploads{0};
    std::atomic<int> stats{0};
    std::atomic<int> lists{0};

    int objectCount() const
    {
        QMutexLocker lock(&m_mutex);
        return int(m_objects.size());
    }

    Capabilities capabilities(const Location& l) const override
    {
        if (l.bucket().isEmpty())
            return Capability::None;
        return Capability::Read | Capability::Write | Capability::Remove | Capability::MakeDirectory |
               Capability::ImplicitDirectories;
    }

    Result<ListPage> list(const Location& dir, const QString& token, OperationContext&) override
    {
        roundTrip();
        ++lists;
        // Flat listing of everything below dir, 1000 per page (enough for walkPrefix()).
        const QString prefix = dir.asDirectory().key();
        QStringList keys;
        {
            QMutexLocker lock(&m_mutex);
            for (auto it = m_objects.cbegin(); it != m_objects.cend(); ++it) {
                if (it.key().startsWith(prefix))
                    keys.push_back(it.key());
            }
        }
        keys.sort();
        const int start = token.isEmpty() ? 0 : token.toInt();
        ListPage page;
        QSet<QString> dirs;
        for (int i = start; i < qMin<qsizetype>(start + 1000, keys.size()); ++i) {
            const QString rest = keys[i].mid(prefix.size());
            const qsizetype slash = rest.indexOf(u'/');
            Entry e;
            if (slash >= 0) {
                if (dirs.contains(rest.left(slash)))
                    continue;
                dirs.insert(rest.left(slash));
                e.name = rest.left(slash);
                e.type = Entry::Type::Directory;
                e.location = Location::s3(m_connection, dir.bucket(), prefix + e.name + u'/');
            } else {
                e.name = rest;
                e.location = Location::s3(m_connection, dir.bucket(), keys[i]);
                QMutexLocker lock(&m_mutex);
                e.size = m_objects.value(keys[i]);
            }
            page.entries.push_back(e);
        }
        if (start + 1000 < keys.size())
            page.nextPageToken = QString::number(start + 1000);
        return page;
    }

    Result<Entry> stat(const Location& l, OperationContext&) override
    {
        roundTrip();
        ++stats;
        Entry e;
        e.location = l;
        e.name = l.name();
        if (l.key().isEmpty() || l.key().endsWith(u'/')) {
            e.type = l.key().isEmpty() ? Entry::Type::Bucket : Entry::Type::Directory;
            return e;
        }
        QMutexLocker lock(&m_mutex);
        auto it = m_objects.constFind(l.key());
        if (it == m_objects.cend())
            return Error::make(ErrorCode::NotFound, QStringLiteral("NoSuchKey"));
        e.size = it.value();
        return e;
    }

    VoidResult upload(const QString& localFile, const Location& to, OperationContext& ctx) override
    {
        roundTrip();
        QFile f(localFile);
        if (!f.open(QIODevice::ReadOnly))
            return Error::make(ErrorCode::Io, f.errorString());
        const qint64 size = f.readAll().size();
        {
            QMutexLocker lock(&m_mutex);
            m_objects.insert(to.key(), size);
        }
        ++uploads;
        ctx.reportProgress(size, size);
        return {};
    }

    VoidResult makeDirectory(const Location&, OperationContext&) override
    {
        roundTrip();
        return {};
    }
    VoidResult remove(const EntryList&, OperationContext&) override { return {}; }
    VoidResult rename(const Location&, const Location&, OperationContext&) override { return unsupported(); }
    VoidResult copy(const Location&, const Location&, OperationContext&) override { return unsupported(); }
    VoidResult download(const Location&, const QString&, OperationContext&) override { return unsupported(); }

private:
    static VoidResult unsupported() { return Error::make(ErrorCode::Unsupported, QStringLiteral("sink")); }
    void roundTrip()
    {
        ++requests;
        if (m_rttMs > 0)
            QThread::msleep(m_rttMs);
    }

    QString m_connection;
    int m_rttMs;
    mutable QMutex m_mutex;
    QHash<QString, qint64> m_objects;
};

std::shared_ptr<S3Provider> makeS3Provider(const test::S3TestEnv& env)
{
    const QString secret = env.secretKey;
    auto session = std::make_shared<S3Session>(env.profile(QStringLiteral("it")), [secret] {
        return Result<ConnectionSecret>(ConnectionSecret{secret, {}});
    });
    auto p = std::make_shared<S3Provider>(session);
    p->setCacheTtlMs(0);
    return p;
}

} // namespace

class TestPerfTransfer : public QObject
{
    Q_OBJECT

private:
    const int m_files = qEnvironmentVariableIntValue("S3FM_PERF_FILES") > 0
                            ? qEnvironmentVariableIntValue("S3FM_PERF_FILES")
                            : 1000;
    const int m_rttMs =
        qEnvironmentVariableIsSet("S3FM_PERF_RTT_MS") ? qEnvironmentVariableIntValue("S3FM_PERF_RTT_MS") : 2;
    static constexpr int kFolders = 100;
    static constexpr int kFileSize = 1024;
    QTemporaryDir m_tmp;
    QString m_source;
    ProviderRegistry m_registry;
    std::shared_ptr<SinkProvider> m_sink;
    std::shared_ptr<S3Provider> m_s3;
    std::unique_ptr<AwsSdkGuard> m_sdk;
    test::S3TestEnv m_env;
    QString m_s3Prefix;
    Report m_report{QStringLiteral("transfers, %1 files of %2 bytes in %3 folders")
                        .arg(m_files)
                        .arg(kFileSize)
                        .arg(kFolders)};

    // Budgets for 10k files (scaled linearly), Release build, with S3FM_PERF_STRICT=1.
    double budget(double msFor10k) const { return msFor10k * qMax(1.0, m_files / 10000.0); }

    static bool waitFinished(TransferJob* job, int timeoutMs)
    {
        QSignalSpy spy(job, &TransferJob::finished);
        return job->isFinished() || spy.wait(timeoutMs);
    }

    TransferRequest uploadRequest(const Location& destination) const
    {
        TransferRequest req;
        req.kind = TransferKind::Copy;
        Entry folder;
        folder.name = QStringLiteral("src");
        folder.type = Entry::Type::Directory;
        folder.location = Location::local(m_source);
        req.sources = {folder};
        req.destination = destination;
        req.destinationIsDirectory = true;
        req.options.conflict = ConflictPolicy::Overwrite;
        return req;
    }

    // Runs one upload through a persisted queue; returns the job's wall time in ms.
    qint64 runUpload(const Location& destination, const QString& stateDir, int timeoutMs)
    {
        TransferQueue queue(&m_registry);
        queue.setStore(std::make_shared<TransferStore>(stateDir));
        TransferSettings settings;
        if (const int files = qEnvironmentVariableIntValue("S3FM_PERF_FILES_PER_JOB"); files > 0)
            settings.filesPerJob = files; // else the app's default
        queue.setSettings(settings);
        QElapsedTimer t;
        t.start();
        TransferJob* job = queue.enqueue(uploadRequest(destination));
        if (!waitFinished(job, timeoutMs)) {
            qWarning("upload did not finish within %d ms", timeoutMs);
            return -1;
        }
        const qint64 ms = t.elapsed();
        if (job->state() != JobState::Done) {
            const auto failures = job->failures();
            qWarning("upload ended in state %d, %d failures, first: %s", int(job->state()),
                     int(failures.size()),
                     failures.isEmpty() ? "" : qPrintable(failures.first().error.toString()));
            return -1;
        }
        return ms;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_tmp.isValid());
        m_source = m_tmp.filePath(QStringLiteral("src"));
        const QByteArray data(kFileSize, 'x');
        for (int d = 0; d < kFolders; ++d)
            QVERIFY(QDir().mkpath(m_source + QStringLiteral("/d%1").arg(d, 3, 10, QChar(u'0'))));
        for (int i = 0; i < m_files; ++i) {
            QFile f(m_source +
                    QStringLiteral("/d%1/file-%2.bin").arg(i % kFolders, 3, 10, QChar(u'0')).arg(i));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(data);
        }
        m_sink = std::make_shared<SinkProvider>(QStringLiteral("sink"), m_rttMs);
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        m_sdk = std::make_unique<AwsSdkGuard>();
        if (m_env.available()) {
            m_s3 = makeS3Provider(m_env);
            m_s3Prefix = QStringLiteral("perf-%1/").arg(QUuid::createUuid().toString(QUuid::Id128).left(10));
        }
        m_registry.setS3Factory([this](const QString& id) -> std::shared_ptr<Provider> {
            if (id == u"sink")
                return m_sink;
            if (id == u"it")
                return m_s3;
            return nullptr;
        });
    }

    void cleanupTestCase()
    {
        if (m_s3) {
            Entry dir;
            dir.type = Entry::Type::Directory;
            dir.location = Location::s3(QStringLiteral("it"), m_env.bucket, m_s3Prefix);
            OperationContext ctx;
            (void)m_s3->remove({dir}, ctx);
        }
        m_registry.clear();
        m_s3.reset();
        m_sdk.reset();
        m_report.print();
    }

    void uploadToSimulatedS3()
    {
        const Location dest =
            Location::s3(QStringLiteral("sink"), QStringLiteral("b"), QStringLiteral("up/"));
        const qint64 ms = runUpload(dest, m_tmp.filePath(QStringLiteral("state-sink")), 600000);
        QVERIFY(ms >= 0);
        QCOMPARE(m_sink->uploads.load(), m_files);
        QCOMPARE(m_sink->objectCount(), m_files);
        m_report.add(QStringLiteral("upload, %1 ms RTT").arg(m_rttMs), double(ms),
                     budget(m_rttMs * 2000.0 + 2000));
        m_report.addValue(QStringLiteral("  requests per file"), double(m_sink->requests.load()) / m_files,
                          1.1, "req");

        // Again, everything exists now (overwrite): one more stat per file is expected.
        // The sink holds the same keys afterwards, so the heap must come back to where it was.
        m_sink->requests = 0;
        const qint64 heapBefore = heapInUse();
        const qint64 again = runUpload(dest, m_tmp.filePath(QStringLiteral("state-sink")), 600000);
        QVERIFY(again >= 0);
        m_report.addMemory(QStringLiteral("  heap kept after the job (per file)"),
                           double(heapInUse() - heapBefore) / m_files, 10);
        m_report.add(QStringLiteral("upload again, overwriting"), double(again),
                     budget(m_rttMs * 3500.0 + 2000));
        m_report.addValue(QStringLiteral("  requests per file"), double(m_sink->requests.load()) / m_files,
                          2.1, "req");
    }

    void restorePersistedJob()
    {
        // A paused job with every task still pending, as after a restart mid-way.
        const QString state = m_tmp.filePath(QStringLiteral("state-restore"));
        {
            TransferQueue queue(&m_registry);
            queue.setStore(std::make_shared<TransferStore>(state));
            TransferJob* job = queue.enqueue(uploadRequest(
                Location::s3(QStringLiteral("sink"), QStringLiteral("b"), QStringLiteral("r/"))));
            // Wait for the expansion (tasks.jsonl written), then stop.
            QVERIFY(QTest::qWaitFor(
                [job] { return job->progress().stage == TransferProgress::Stage::Transferring; }, 60000));
            queue.pause(job);
            QVERIFY(QTest::qWaitFor([job] { return job->state() == JobState::Paused; }, 60000));
            queue.shutdown();
        }
        const auto saved = TransferStore(state).loadAll();
        QCOMPARE(saved.size(), 1);
        QVERIFY(saved.first().tasks.size() > m_files); // files + folders
        QElapsedTimer t;
        t.start();
        TransferQueue queue(&m_registry);
        queue.setStore(std::make_shared<TransferStore>(state));
        QCOMPARE(queue.restore(), 1);
        m_report.add(QStringLiteral("restore a persisted job"), double(t.elapsed()), budget(1000));
        queue.remove(queue.jobs().first());
    }

    void uploadToS3Endpoint()
    {
        S3FM_REQUIRE_S3(m_env);
        const Location dest = Location::s3(QStringLiteral("it"), m_env.bucket, m_s3Prefix);
        const qint64 ms = runUpload(dest, m_tmp.filePath(QStringLiteral("state-s3")), 1800000);
        QVERIFY(ms >= 0);
        m_report.add(QStringLiteral("upload to the S3 endpoint"), double(ms), budget(60000));
        m_report.addValue(QStringLiteral("  files per second"),
                          m_files * 1000.0 / double(qMax<qint64>(1, ms)),
                          std::numeric_limits<double>::infinity(), "/s");
        OperationContext ctx;
        auto listed =
            m_s3->listAll(dest.child(QStringLiteral("src"), true).child(QStringLiteral("d000"), true), ctx);
        QVERIFY(listed);
        QCOMPARE(listed->size(), (m_files + kFolders - 1) / kFolders);
    }
};

QTEST_MAIN(TestPerfTransfer)
#include "tst_perf_transfer.moc"
