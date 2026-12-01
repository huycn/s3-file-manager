// Folder synchronization (task 10.3) against MinIO: mirroring a local tree to S3 (multipart
// objects, empty folders, extraneous objects deleted), S3 back to a local folder, two-way, and
// a second comparison that finds nothing left to do.
//
// Real Amazon S3 instead of MinIO (writes and deletes objects below the prefix):
//   S3FM_TEST_AWS_PROFILE        profile in ~/.aws/config (run `aws sso login` first for SSO)
//   S3FM_TEST_AWS_BUCKET         bucket
//   S3FM_TEST_AWS_WRITE_PREFIX   key prefix the test may write below, e.g. "scratch/"

#include "common/S3TestEnv.h"
#include "core/ProviderRegistry.h"
#include "providers/ContentCompare.h"
#include "providers/local/LocalProvider.h"
#include "providers/s3/AwsSdk.h"
#include "providers/s3/S3Provider.h"
#include "providers/s3/S3Session.h"
#include "transfer/Sync.h"
#include "transfer/TransferJob.h"
#include "transfer/TransferQueue.h"

#include <QDir>
#include <QFile>
#include <QRandomGenerator>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>

#include <cstring>

using namespace s3fm;

namespace {

constexpr qint64 MiB = 1024 * 1024;

QByteArray randomBytes(qint64 n)
{
    QByteArray data(n, Qt::Uninitialized);
    for (qint64 i = 0; i < n; i += 4) {
        const quint32 v = QRandomGenerator::global()->generate();
        std::memcpy(data.data() + i, &v, size_t(qMin<qint64>(4, n - i)));
    }
    return data;
}

void writeFile(const QString& path, const QByteArray& data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

QByteArray readFile(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

QString describe(const SyncPlan& plan)
{
    QStringList out;
    for (const SyncItem& item : plan.items) {
        if (item.action != SyncAction::None)
            out.push_back(item.path + u':' + QString::number(int(item.action)));
    }
    return out.join(u' ');
}

} // namespace

class TestS3Sync : public QObject
{
    Q_OBJECT

private:
    test::S3TestEnv m_env;
    std::unique_ptr<AwsSdkGuard> m_sdk;
    std::shared_ptr<S3Provider> m_s3;
    std::shared_ptr<LocalProvider> m_local = std::make_shared<LocalProvider>();
    ProviderRegistry m_registry;
    QTemporaryDir m_tmp;
    QString m_prefix;
    QString m_bucket;
    QString m_connection = QStringLiteral("it");
    bool m_available = false;

    Location loc(const QString& rel) const { return Location::s3(m_connection, m_bucket, m_prefix + rel); }
    Location localDir(const QString& rel) const { return Location::local(m_tmp.filePath(rel)).asDirectory(); }
    QString local(const QString& rel) const { return m_tmp.filePath(rel); }

    void upload(const QString& rel, const QByteArray& data)
    {
        const QString file = m_tmp.filePath(QStringLiteral("upload.tmp"));
        writeFile(file, data);
        OperationContext ctx;
        auto r = m_s3->upload(file, loc(rel), ctx);
        QVERIFY2(r, r ? "" : qPrintable(r.error().toString()));
        QFile::remove(file);
    }

    QStringList keys(const QString& rel)
    {
        QStringList out;
        OperationContext ctx;
        const Location base = loc(rel).asDirectory();
        (void)m_s3->walk(
            base,
            [&](const Entry& e) {
                if (!e.isDirectory())
                    out.push_back(base.relativePathTo(e.location));
                return true;
            },
            ctx);
        out.sort();
        return out;
    }

    SyncPlan plan(const Location& left, const Location& right, const SyncOptions& options)
    {
        OperationContext ctx;
        auto result = planSync(*m_registry.providerFor(left), left, *m_registry.providerFor(right), right,
                               options, makeContentComparer(&m_registry), ctx);
        if (!result)
            qWarning("planSync failed: %s", qPrintable(result.error().toString()));
        return result ? result.value() : SyncPlan{};
    }

    // Runs the plan's jobs; true when all are Done.
    bool run(const SyncPlan& plan)
    {
        TransferQueue queue(&m_registry);
        TransferSettings settings;
        settings.multipartThreshold = 5 * MiB;
        settings.partSize = 5 * MiB;
        queue.setSettings(settings);
        QList<TransferJob*> jobs;
        for (const TransferRequest& r : syncRequests(plan))
            jobs.push_back(queue.enqueue(r));
        const bool finished = QTest::qWaitFor(
            [&] {
                return std::all_of(jobs.cbegin(), jobs.cend(),
                                   [](TransferJob* j) { return j->isFinished(); });
            },
            120000);
        bool ok = finished;
        for (TransferJob* j : std::as_const(jobs)) {
            for (const TransferFailure& f : j->failures())
                qWarning("%s: %s", qPrintable(f.item), qPrintable(f.error.toString()));
            ok = ok && j->state() == JobState::Done;
        }
        return ok;
    }

private Q_SLOTS:
    void initTestCase()
    {
        m_sdk = std::make_unique<AwsSdkGuard>();
        const QString awsProfile = qEnvironmentVariable("S3FM_TEST_AWS_PROFILE");
        const QString awsBucket = qEnvironmentVariable("S3FM_TEST_AWS_BUCKET");
        const QString awsPrefix = qEnvironmentVariable("S3FM_TEST_AWS_WRITE_PREFIX");
        QString base;
        if (!awsProfile.isEmpty() && !awsBucket.isEmpty() && !awsPrefix.isEmpty()) {
            ConnectionProfile p = ConnectionProfile::fromPreset(ConnectionProfile::Preset::AmazonS3);
            p.id = m_connection = QStringLiteral("aws");
            p.credentialSource = ConnectionProfile::CredentialSource::AwsProfile;
            p.awsProfile = awsProfile;
            p.connectTimeoutMs = 5000;
            p.requestTimeoutMs = 30000;
            m_s3 = std::make_shared<S3Provider>(std::make_shared<S3Session>(p, nullptr));
            m_bucket = awsBucket;
            base = awsPrefix.endsWith(u'/') ? awsPrefix : awsPrefix + u'/';
            qInfo() << "Real S3:" << m_bucket << base;
        } else if (m_env.available()) {
            const QString secret = m_env.secretKey;
            auto session = std::make_shared<S3Session>(
                m_env.profile(), [secret] { return Result<ConnectionSecret>(ConnectionSecret{secret, {}}); });
            m_s3 = std::make_shared<S3Provider>(session);
            m_bucket = m_env.bucket;
        } else {
            return;
        }
        m_available = true;
        m_s3->setCacheTtlMs(0);
        m_registry.setLocalProvider(m_local);
        m_registry.setS3Factory([this](const QString&) -> std::shared_ptr<Provider> { return m_s3; });
        m_prefix =
            base + QStringLiteral("s3fm-sync-%1/").arg(QUuid::createUuid().toString(QUuid::Id128).left(10));
    }

    void cleanupTestCase()
    {
        if (m_available) {
            Entry dir;
            dir.type = Entry::Type::Directory;
            dir.location = loc({}).asDirectory();
            OperationContext ctx;
            (void)m_s3->remove({dir}, ctx);
        }
        m_registry.clear();
        m_s3.reset();
        m_sdk.reset();
    }

    void mirrorLocalToS3()
    {
        if (!m_available)
            QSKIP("S3FM_TEST_ENDPOINT not set (run: eval \"$(scripts/dev-minio.sh env)\")");
        const QByteArray big = randomBytes(12 * MiB + 3);
        writeFile(local(QStringLiteral("up/a.txt")), "alpha");
        writeFile(local(QStringLiteral("up/name with space.txt")), "space");
        writeFile(local(QStringLiteral("up/dir/b.txt")), "bravo");
        writeFile(local(QStringLiteral("up/dir/deep/c.txt")), "charlie");
        writeFile(local(QStringLiteral("up/big.bin")), big);
        writeFile(local(QStringLiteral("up/skip.tmp")), "excluded");
        QDir().mkpath(local(QStringLiteral("up/empty")));
        upload(QStringLiteral("up/extra.txt"), "extra");
        upload(QStringLiteral("up/old/x.txt"), "x");
        upload(QStringLiteral("up/dir/b.txt"), "stale content");
        upload(QStringLiteral("up/keep.tmp"), "excluded too"); // not deleted: excluded

        SyncOptions o;
        o.deleteExtraneous = true;
        o.exclude = {QStringLiteral("*.tmp")};
        const Location src = localDir(QStringLiteral("up"));
        const Location dst = loc(QStringLiteral("up/"));
        SyncPlan p = plan(src, dst, o);
        QVERIFY(!p.items.isEmpty());
        const SyncSummary s = summarizeSync(p);
        QCOMPARE(s.copyRightFiles, 5); // a, name with space, dir/b (changed), dir/deep/c, big
        QCOMPARE(s.deleteRight, 3);    // extra.txt, old, old/x.txt
        QVERIFY(run(p));
        QCOMPARE(keys(QStringLiteral("up")),
                 (QStringList{QStringLiteral("a.txt"), QStringLiteral("big.bin"), QStringLiteral("dir/b.txt"),
                              QStringLiteral("dir/deep/c.txt"), QStringLiteral("keep.tmp"),
                              QStringLiteral("name with space.txt")}));
        OperationContext ctx;
        QVERIFY(m_s3->exists(loc(QStringLiteral("up/empty/")), ctx).value()); // folder marker
        QVERIFY(
            m_s3->stat(loc(QStringLiteral("up/big.bin")), ctx).value().etag.endsWith(QStringLiteral("-3")));

        // Uploaded objects are newer than the files, and their content matches: nothing to do,
        // with content checks (multipart ETag recomputed) and without (same size, destination newer).
        p = plan(src, dst, o);
        QVERIFY2(!summarizeSync(p).hasWork(), qPrintable(describe(p)));
        QCOMPARE(p.unverified, 0);
        SyncOptions quick = o;
        quick.compare.compareContent = false;
        p = plan(src, dst, quick);
        QVERIFY2(!summarizeSync(p).hasWork(), qPrintable(describe(p)));

        // A changed file is the only thing to copy.
        writeFile(local(QStringLiteral("up/a.txt")), "alpha 2");
        p = plan(src, dst, o);
        QCOMPARE(describe(p), QStringLiteral("a.txt:%1").arg(int(SyncAction::CopyToRight)));
    }

    void s3ToLocalAndTwoWay()
    {
        if (!m_available)
            QSKIP("S3FM_TEST_ENDPOINT not set (run: eval \"$(scripts/dev-minio.sh env)\")");
        upload(QStringLiteral("down/one.txt"), "one");
        upload(QStringLiteral("down/sub/two.txt"), "two");
        upload(QStringLiteral("down/sub/deeper/three.txt"), "three");
        QDir().mkpath(local(QStringLiteral("down")));
        writeFile(local(QStringLiteral("down/stray.txt")), "stray");

        // Right (S3) to left (local), mirror.
        SyncOptions o;
        o.direction = SyncDirection::RightToLeft;
        o.deleteExtraneous = true;
        const Location l = localDir(QStringLiteral("down"));
        const Location r = loc(QStringLiteral("down/"));
        SyncPlan p = plan(l, r, o);
        QVERIFY(run(p));
        QCOMPARE(readFile(local(QStringLiteral("down/one.txt"))), QByteArray("one"));
        QCOMPARE(readFile(local(QStringLiteral("down/sub/deeper/three.txt"))), QByteArray("three"));
        QVERIFY(!QFileInfo::exists(local(QStringLiteral("down/stray.txt"))));
        p = plan(l, r, o);
        QVERIFY2(!summarizeSync(p).hasWork(), qPrintable(describe(p)));

        // Both ways: a new file on each side crosses over.
        writeFile(local(QStringLiteral("down/sub/from-local.txt")), "local");
        upload(QStringLiteral("down/from-s3.txt"), "s3");
        SyncOptions both;
        both.direction = SyncDirection::Both;
        p = plan(l, r, both);
        QCOMPARE(syncRequests(p).size(), 2);
        QVERIFY(run(p));
        QCOMPARE(readFile(local(QStringLiteral("down/from-s3.txt"))), QByteArray("s3"));
        QVERIFY(keys(QStringLiteral("down")).contains(QStringLiteral("sub/from-local.txt")));
        p = plan(l, r, both);
        QVERIFY2(!summarizeSync(p).hasWork(), qPrintable(describe(p)));
    }

    void s3ToS3()
    {
        if (!m_available)
            QSKIP("S3FM_TEST_ENDPOINT not set (run: eval \"$(scripts/dev-minio.sh env)\")");
        upload(QStringLiteral("a/x.txt"), "x");
        upload(QStringLiteral("a/d/y.txt"), "y");
        upload(QStringLiteral("b/x.txt"), "old x");
        upload(QStringLiteral("b/z.txt"), "z");
        SyncOptions o;
        o.deleteExtraneous = true;
        const Location a = loc(QStringLiteral("a/"));
        const Location b = loc(QStringLiteral("b/"));
        SyncPlan p = plan(a, b, o);
        QVERIFY(run(p)); // server-side copies
        QCOMPARE(keys(QStringLiteral("b")),
                 (QStringList{QStringLiteral("d/y.txt"), QStringLiteral("x.txt")}));
        p = plan(a, b, o);
        QVERIFY2(!summarizeSync(p).hasWork(), qPrintable(describe(p)));
    }
};

QTEST_GUILESS_MAIN(TestS3Sync)
#include "tst_s3sync.moc"
