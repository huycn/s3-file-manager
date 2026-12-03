// Proxy settings (task 11.6): parsing and storage, and that S3 requests really go through the
// configured proxy. A local fake proxy records each request and answers 403; the endpoint's
// host does not resolve, so a request only reaches anything through the proxy.

#include "connections/NetworkSettings.h"
#include "connections/SecretStore.h"
#include "providers/s3/AwsSdk.h"
#include "providers/s3/S3Session.h"

#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <memory>

using namespace s3fm;
using namespace Qt::StringLiterals;

namespace {

// Answers every request with 403 and keeps its header block. With `requireAuth`, a request
// without proxy credentials gets a 407 challenge first (WinHTTP sends them only then).
class FakeProxy : public QTcpServer
{
public:
    QStringList requests;
    bool requireAuth = false;

    FakeProxy()
    {
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket* socket = nextPendingConnection()) {
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket] {
                    QByteArray& buffer = m_buffers[socket];
                    buffer += socket->readAll();
                    if (!buffer.contains("\r\n\r\n"))
                        return;
                    const QByteArray head = buffer.left(buffer.indexOf("\r\n\r\n"));
                    requests << QString::fromLatin1(head);
                    buffer.clear();
                    if (requireAuth && !head.toLower().contains("\r\nproxy-authorization:"))
                        socket->write("HTTP/1.1 407 Proxy Authentication Required\r\n"
                                      "Proxy-Authenticate: Basic realm=\"test\"\r\n"
                                      "Content-Length: 0\r\nConnection: close\r\n\r\n");
                    else
                        socket->write(
                            "HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                    socket->disconnectFromHost();
                });
                connect(socket, &QTcpSocket::disconnected, socket, [this, socket] {
                    m_buffers.remove(socket);
                    socket->deleteLater();
                });
            }
        });
    }

    QString url() const { return u"http://127.0.0.1:%1"_s.arg(serverPort()); }

private:
    QHash<QTcpSocket*, QByteArray> m_buffers;
};

} // namespace

class TestProxy : public QObject
{
    Q_OBJECT

    std::unique_ptr<AwsSdkGuard> m_sdk;
    std::shared_ptr<MemorySecretStore> m_secrets = std::make_shared<MemorySecretStore>();
    FakeProxy m_proxy;

    static ConnectionProfile profile()
    {
        ConnectionProfile p = ConnectionProfile::fromPreset(ConnectionProfile::Preset::Custom);
        p.id = u"proxied"_s;
        p.endpoint = u"http://s3.proxy-test.invalid:9000"_s;
        p.region = u"us-east-1"_s;
        p.addressing = ConnectionProfile::Addressing::Path;
        p.credentialSource = ConnectionProfile::CredentialSource::Anonymous;
        p.connectTimeoutMs = 2000;
        p.requestTimeoutMs = 2000;
        return p;
    }

    static ProxySettings withMode(ProxySettings::Mode mode)
    {
        ProxySettings p;
        p.mode = mode;
        return p;
    }

    ProxySettings manual(const QString& user = {}, const QStringList& bypass = {}) const
    {
        ProxySettings p;
        p.mode = ProxySettings::Mode::Manual;
        p.url = m_proxy.url();
        p.username = user;
        p.bypass = bypass;
        return p;
    }

    // Lists the buckets once on a worker thread while this thread serves the proxy.
    static void request(S3Session& session)
    {
        auto future = QtConcurrent::run([&session] { return testConnection(session); });
        QVERIFY(QTest::qWaitFor([&] { return future.isFinished(); }, 30000));
        QVERIFY(!future.result().ok); // nothing answers successfully
    }

private slots:
    void initTestCase()
    {
        qunsetenv("http_proxy");
        qunsetenv("HTTP_PROXY");
        qunsetenv("https_proxy");
        qunsetenv("HTTPS_PROXY");
        qunsetenv("all_proxy");
        qunsetenv("ALL_PROXY");
        qputenv("AWS_EC2_METADATA_DISABLED", "true");
        QVERIFY(m_proxy.listen(QHostAddress::LocalHost));
        m_sdk = std::make_unique<AwsSdkGuard>();
        network::setSecretStore(m_secrets);
    }

    void cleanup()
    {
        m_proxy.requests.clear();
        m_proxy.requireAuth = false;
        network::setProxy({});
        QVERIFY(network::setProxyPassword({}));
    }

    void parsing_data()
    {
        QTest::addColumn<QString>("url");
        QTest::addColumn<bool>("valid");
        QTest::addColumn<QString>("scheme");
        QTest::addColumn<int>("port");
        QTest::newRow("http") << u"http://proxy:3128"_s << true << u"http"_s << 3128;
        QTest::newRow("no scheme") << u"proxy.example.com:8080"_s << true << u"http"_s << 8080;
        QTest::newRow("https default port") << u"https://proxy"_s << true << u"https"_s << 443;
        QTest::newRow("http default port") << u"http://proxy/"_s << true << u"http"_s << 80;
        QTest::newRow("spaces") << u"  http://proxy:1 "_s << true << u"http"_s << 1;
        QTest::newRow("socks") << u"socks5://proxy:1080"_s << false << QString() << 0;
        QTest::newRow("user info") << u"http://u:p@proxy:1"_s << false << QString() << 0;
        QTest::newRow("path") << u"http://proxy:1/x"_s << false << QString() << 0;
        QTest::newRow("empty") << QString() << false << QString() << 0;
        QTest::newRow("bad port") << u"http://proxy:99999"_s << false << QString() << 0;
    }

    void parsing()
    {
        QFETCH(QString, url);
        QFETCH(bool, valid);
        ProxySettings p;
        p.mode = ProxySettings::Mode::Manual;
        p.url = url;
        QString gotScheme, host;
        int gotPort = 0;
        QCOMPARE(p.parse(&gotScheme, &host, &gotPort), valid);
        QCOMPARE(p.validate().isEmpty(), valid);
        if (valid) {
            QFETCH(QString, scheme);
            QFETCH(int, port);
            QCOMPARE(gotScheme, scheme);
            QCOMPARE(gotPort, port);
            QVERIFY(!host.isEmpty());
        }
        p.mode = ProxySettings::Mode::System; // only Manual needs an address
        QVERIFY(p.validate().isEmpty());
    }

    void storage()
    {
        QTemporaryDir dir;
        QSettings settings(dir.filePath(u"s.ini"_s), QSettings::IniFormat);
        ProxySettings loaded;
        loaded.load(settings);
        QCOMPARE(loaded, ProxySettings{}); // defaults: system proxy
        const ProxySettings p = manual(u"alice"_s, {u"localhost"_s, u".corp.example"_s});
        p.save(settings);
        loaded.load(settings);
        QCOMPARE(loaded, p);
        QVERIFY(!settings.allKeys().join(u' ').contains(u"assword"_s)); // never in the settings
        QVERIFY(!p.bypasses(u"s3.example.com"_s));
        QVERIFY(p.bypasses(u"LOCALHOST"_s));
        QVERIFY(p.bypasses(u"minio.corp.example"_s));
        QVERIFY(p.bypasses(u"corp.example"_s));
        QVERIFY(!p.bypasses(u"notcorp.example"_s));
        ProxySettings star = p;
        star.bypass = {u"*.amazonaws.com"_s};
        QVERIFY(star.bypasses(u"bucket.s3.us-east-1.amazonaws.com"_s));
        star.bypass = {u"*"_s};
        QVERIFY(star.bypasses(u"anything"_s));
        QCOMPARE(ProxySettings::splitHosts(u" a, b;c\n d "_s), QStringList({u"a"_s, u"b"_s, u"c"_s, u"d"_s}));
    }

    void password()
    {
        network::setProxy(manual(u"alice"_s));
        QVERIFY(!network::hasProxyPassword());
        const quint64 before = network::proxyGeneration();
        QVERIFY(network::setProxyPassword(u"s3cret"_s));
        QVERIFY(network::proxyGeneration() != before);
        QCOMPARE(m_secrets->read(QString::fromLatin1(ProxySettings::kSecretKey)).value(), u"s3cret"_s);
        QVERIFY(network::hasProxyPassword());
        QCOMPARE(network::proxyPassword().value(), u"s3cret"_s);
        // No user name, or no manual proxy: no password is used.
        network::setProxy(manual());
        QCOMPARE(network::proxyPassword().value(), QString());
        QVERIFY(network::setProxyPassword({}));
        QVERIFY(!m_secrets->read(QString::fromLatin1(ProxySettings::kSecretKey)));
    }

    void manualProxyCarriesRequests()
    {
        network::setProxy(manual(u"alice"_s));
        QVERIFY(network::setProxyPassword(u"s3cret"_s));
        m_proxy.requireAuth = true;
        S3Session session(profile(), nullptr);
        request(session);
        QVERIFY(!m_proxy.requests.isEmpty());
        // Absolute-form request line for the endpoint, with the proxy credentials (at once with
        // curl, after the 407 challenge with WinHTTP).
        const QString first = m_proxy.requests.first();
        QVERIFY2(first.startsWith(u"GET http://s3.proxy-test.invalid:9000/"_s), qPrintable(first));
        const QString credentials =
            u"Proxy-Authorization: Basic "_s + QString::fromLatin1("alice:s3cret"_ba.toBase64());
        QVERIFY2(std::any_of(m_proxy.requests.cbegin(), m_proxy.requests.cend(),
                             [&](const QString& r) { return r.contains(credentials, Qt::CaseInsensitive); }),
                 qPrintable(m_proxy.requests.join(u"\n---\n"_s)));
    }

    void settingsApplyToExistingSessions()
    {
        S3Session session(profile(), nullptr);
        network::setProxy(withMode(ProxySettings::Mode::None));
        request(session); // direct: the name does not resolve
        QVERIFY(m_proxy.requests.isEmpty());
        network::setProxy(manual());
        request(session); // the same session now goes through the proxy
        QVERIFY(!m_proxy.requests.isEmpty());
        m_proxy.requests.clear();
        network::setProxy(manual({}, {u"s3.proxy-test.invalid"_s}));
        request(session); // bypassed
        QVERIFY(m_proxy.requests.isEmpty());
    }

    void systemProxy()
    {
#ifdef Q_OS_WIN
        QSKIP("Windows takes the system proxy from its own settings, not the environment");
#else
        // With curl, the system proxy is the environment's.
        qputenv("http_proxy", m_proxy.url().toUtf8());
        S3Session session(profile(), nullptr);
        network::setProxy(withMode(ProxySettings::Mode::System));
        request(session);
        const bool viaSystem = !m_proxy.requests.isEmpty();
        m_proxy.requests.clear();
        network::setProxy(withMode(ProxySettings::Mode::None));
        request(session);
        const bool viaNone = !m_proxy.requests.isEmpty();
        qunsetenv("http_proxy");
        QVERIFY(viaSystem);
        QVERIFY(!viaNone); // "No proxy" ignores the environment
#endif
    }
};

QTEST_GUILESS_MAIN(TestProxy)
#include "tst_proxy.moc"
