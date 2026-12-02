#include "app/CommandLine.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace s3fm;
using namespace Qt::StringLiterals;

namespace {

ConnectionProfile profile(const QString& id, const QString& name, const QString& endpoint = {})
{
    ConnectionProfile p;
    p.id = id;
    p.name = name;
    p.endpoint = endpoint;
    return p;
}

} // namespace

class TestCommandLine : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    QList<ConnectionProfile> m_profiles = {profile(u"minio"_s, u"Local MinIO"_s, u"http://127.0.0.1:9000"_s),
                                           profile(u"aws-dev"_s, u"AWS dev"_s)};

    Location resolve(const QString& arg, const QString& connection = {}, QString* error = nullptr)
    {
        const auto r = resolveStartupLocation(arg, connection, m_profiles, m_tmp.path());
        if (!r) {
            if (error)
                *error = r.error().message;
            return {};
        }
        return r.value();
    }

private Q_SLOTS:
    void initTestCase()
    {
        QCoreApplication::setApplicationName(u"S3 File Manager"_s);
        QCoreApplication::setApplicationVersion(u"9.9.9"_s);
        QVERIFY(QDir().mkpath(m_tmp.filePath(u"dir/sub"_s)));
        QFile f(m_tmp.filePath(u"dir/file.txt"_s));
        QVERIFY(f.open(QIODevice::WriteOnly));
    }

    void parsing()
    {
        CommandLine c = parseCommandLine({u"s3fm"_s});
        QCOMPARE(c.outcome, CommandLine::Outcome::Run);
        QVERIFY(c.left.isEmpty() && c.right.isEmpty() && !c.newTab);

        c = parseCommandLine({u"s3fm"_s, u"s3://bucket/prefix"_s});
        QCOMPARE(c.left, u"s3://bucket/prefix"_s);
        QVERIFY(c.right.isEmpty());

        c = parseCommandLine({u"s3fm"_s, u"a"_s, u"b"_s, u"-t"_s, u"--connection"_s, u"AWS dev"_s});
        QCOMPARE(c.outcome, CommandLine::Outcome::Run);
        QCOMPARE(c.left, u"a"_s);
        QCOMPARE(c.right, u"b"_s);
        QVERIFY(c.newTab);
        QCOMPARE(c.connection, u"AWS dev"_s);

        // --right alone; a positional fills the free side.
        c = parseCommandLine({u"s3fm"_s, u"--right"_s, u"r"_s});
        QVERIFY(c.left.isEmpty());
        QCOMPARE(c.right, u"r"_s);
        c = parseCommandLine({u"s3fm"_s, u"-r"_s, u"r"_s, u"x"_s});
        QCOMPARE(c.left, u"x"_s);
        QCOMPARE(c.right, u"r"_s);

        c = parseCommandLine({u"s3fm"_s, u"a"_s, u"b"_s, u"c"_s});
        QCOMPARE(c.outcome, CommandLine::Outcome::Error);
        QVERIFY(c.message.contains(u"c"_s));
        c = parseCommandLine({u"s3fm"_s, u"--bogus"_s});
        QCOMPARE(c.outcome, CommandLine::Outcome::Error);
        QVERIFY(c.message.contains(u"bogus"_s));

        c = parseCommandLine({u"s3fm"_s, u"--help"_s});
        QCOMPARE(c.outcome, CommandLine::Outcome::Exit);
        QVERIFY(c.message.contains(u"--new-tab"_s));
        QCOMPARE(parseCommandLine({u"s3fm"_s, u"--help-all"_s}).outcome, CommandLine::Outcome::Exit);
        c = parseCommandLine({u"s3fm"_s, u"-v"_s});
        QCOMPARE(c.outcome, CommandLine::Outcome::Exit);
        QCOMPARE(c.message, u"S3 File Manager 9.9.9"_s);
    }

    void localLocations()
    {
        QCOMPARE(resolve(u"dir"_s), Location::local(m_tmp.filePath(u"dir"_s)));
        QCOMPARE(resolve(u"./dir/../dir/sub"_s), Location::local(m_tmp.filePath(u"dir/sub"_s)));
        QCOMPARE(resolve(m_tmp.filePath(u"dir/file.txt"_s)), Location::local(m_tmp.filePath(u"dir/file.txt"_s)));
        QCOMPARE(resolve(QUrl::fromLocalFile(m_tmp.filePath(u"dir"_s)).toString()),
                 Location::local(m_tmp.filePath(u"dir"_s)));
        QCOMPARE(resolve(u"~"_s), Location::local(QDir::homePath()));
        QString error;
        QVERIFY(!resolve(u"missing"_s, {}, &error).isValid());
        QVERIFY(error.contains(u"missing"_s));
        QVERIFY(!resolve(u"  "_s).isValid());
    }

    void s3Locations()
    {
        // A bare bucket goes to the first AWS connection, or to the one named.
        QCOMPARE(resolve(u"s3://bucket/prefix"_s), Location::s3(u"aws-dev"_s, u"bucket"_s, u"prefix"_s));
        QCOMPARE(resolve(u"s3://bucket/prefix/"_s, u"local minio"_s),
                 Location::s3(u"minio"_s, u"bucket"_s, u"prefix/"_s));
        QCOMPARE(resolve(u"s3://bucket"_s, u"minio"_s), Location::s3(u"minio"_s, u"bucket"_s));
        QCOMPARE(resolve(u"S3:/bucket/k"_s), Location::s3(u"aws-dev"_s, u"bucket"_s, u"k"_s));
        // A connection id as the first segment.
        QCOMPARE(resolve(u"s3://minio/bucket/a b/"_s), Location::s3(u"minio"_s, u"bucket"_s, u"a b/"_s));
        QCOMPARE(resolve(u"s3://"_s), Location::s3Root());
        // URLs of S3 and of saved endpoints.
        QCOMPARE(resolve(u"https://bucket.s3.eu-west-1.amazonaws.com/x/y.txt"_s),
                 Location::s3(u"aws-dev"_s, u"bucket"_s, u"x/y.txt"_s));
        QCOMPARE(resolve(u"http://127.0.0.1:9000/bucket/docs/"_s), Location::s3(u"minio"_s, u"bucket"_s, u"docs/"_s));

        QString error;
        QVERIFY(!resolve(u"s3://bucket"_s, u"nope"_s, &error).isValid());
        QVERIFY(error.contains(u"nope"_s));
        QVERIFY(!resolve(u"https://example.com/x"_s, {}, &error).isValid());
        QVERIFY(error.contains(u"example.com"_s));
        const auto none = resolveStartupLocation(u"s3://bucket"_s, {}, {}, m_tmp.path());
        QVERIFY(!none);
        QVERIFY(none.error().message.contains(u"connection"_s));
    }
};

QTEST_GUILESS_MAIN(TestCommandLine)
#include "tst_commandline.moc"
