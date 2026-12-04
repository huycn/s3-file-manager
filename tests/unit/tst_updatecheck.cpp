// Update check (connections/UpdateCheck.h): latest.json, the weekly schedule, the proxy, and the
// checker against a local HTTP server (redirect like GitHub's, errors, proxy credentials).

#include "common/TinyHttpServer.h"
#include "connections/NetworkSettings.h"
#include "connections/SecretStore.h"
#include "connections/UpdateCheck.h"

#include <QNetworkProxy>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

using namespace s3fm;
using namespace Qt::StringLiterals;

class TestUpdateCheck : public QObject
{
    Q_OBJECT

    std::shared_ptr<MemorySecretStore> m_secrets = std::make_shared<MemorySecretStore>();

    static QByteArray latestJson(const char* version)
    {
        return QByteArray("{\"version\": \"") + version
               + "\", \"page\": \"https://github.com/huycn/s3-file-manager/releases/tag/v" + version + "\"}";
    }

    // Runs one check; returns the checked() or failed() arguments.
    static QList<QVariant> run(UpdateChecker& checker, bool* succeeded, bool automatic = false)
    {
        QSignalSpy checked(&checker, &UpdateChecker::checked);
        QSignalSpy failed(&checker, &UpdateChecker::failed);
        checker.check(automatic);
        [&] { QTRY_VERIFY_WITH_TIMEOUT(checked.size() + failed.size() == 1, 10000); }();
        *succeeded = checked.size() == 1;
        return checked.isEmpty() ? (failed.isEmpty() ? QList<QVariant>() : failed.first()) : checked.first();
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(u"s3fm-tests"_s);
        QCoreApplication::setApplicationName(u"tst_updatecheck"_s);
        QSettings().clear();
        network::setSecretStore(m_secrets);
    }

    void cleanup()
    {
        QSettings().clear();
        network::setProxy({});
        QVERIFY(network::setProxyPassword({}));
    }

    void parseLatest_data()
    {
        QTest::addColumn<QByteArray>("json");
        QTest::addColumn<QString>("version"); // empty: invalid
        QTest::addColumn<QString>("page");
        const QString releases = updates::releasesPage().toString();
        const QString tag = u"https://github.com/huycn/s3-file-manager/releases/tag/v1.2.3"_s;
        QTest::newRow("valid") << latestJson("1.2.3") << u"1.2.3"_s << tag;
        QTest::newRow("v prefix") << QByteArray("{\"version\":\"v1.10.0\"}") << u"1.10.0"_s << releases;
        QTest::newRow("http page") << QByteArray("{\"version\":\"2.0.0\",\"page\":\"http://evil.example/x\"}")
                                   << u"2.0.0"_s << releases;
        QTest::newRow("script page")
            << QByteArray("{\"version\":\"2.0.0\",\"page\":\"javascript:alert(1)\"}") << u"2.0.0"_s << releases;
        QTest::newRow("not json") << QByteArray("<html>") << QString() << QString();
        QTest::newRow("array") << QByteArray("[]") << QString() << QString();
        QTest::newRow("no version") << QByteArray("{\"page\":\"https://x.example/\"}") << QString() << QString();
        QTest::newRow("words") << QByteArray("{\"version\":\"latest\"}") << QString() << QString();
        QTest::newRow("suffix") << QByteArray("{\"version\":\"1.2.3-beta\"}") << QString() << QString();
    }

    void parseLatest()
    {
        QFETCH(QByteArray, json);
        QFETCH(QString, version);
        QFETCH(QString, page);
        const auto r = updates::parseLatest(json);
        QCOMPARE(r.ok(), !version.isEmpty());
        if (!r) {
            QCOMPARE(r.error().code, ErrorCode::InvalidArgument);
            return;
        }
        QCOMPARE(r->version.toString(), version);
        QCOMPARE(r->page.toString(), page);
    }

    void versionOrder()
    {
        QVERIFY(QVersionNumber::fromString(u"1.0.10"_s) > QVersionNumber::fromString(u"1.0.9"_s));
        QVERIFY(!updates::currentVersion().isNull());
    }

    void schedule()
    {
        QVERIFY(updates::enabled()); // the default
        updates::setEnabled(false);
        QVERIFY(!updates::enabled());
        updates::setEnabled(true);

        const QDateTime t0 = QDateTime::fromString(u"2026-12-01T10:00:00Z"_s, Qt::ISODate);
        QVERIFY(updates::due(t0)); // never checked
        updates::recordCheck(t0, true);
        QVERIFY(!updates::due(t0.addDays(6).addSecs(23 * 3600)));
        QVERIFY(updates::due(t0.addDays(7)));
        // A failure after that: the next try a day later, not at every start.
        updates::recordCheck(t0.addDays(7), false);
        QVERIFY(!updates::due(t0.addDays(7).addSecs(23 * 3600)));
        QVERIFY(updates::due(t0.addDays(8)));
        // A failure within the week does not bring the weekly check forward.
        updates::recordCheck(t0.addDays(8), true);
        updates::recordCheck(t0.addDays(10), false);
        QVERIFY(!updates::due(t0.addDays(12)));
        QVERIFY(updates::due(t0.addDays(15)));
        // A check "in the future" (the clock went back) does not block checks.
        QSettings().clear();
        updates::recordCheck(t0.addDays(30), true);
        QVERIFY(updates::due(t0));
    }

    void proxies()
    {
        const QNetworkProxyQuery query(QUrl(u"https://github.com/huycn/s3-file-manager"_s));
        ProxySettings p;
        p.mode = ProxySettings::Mode::None;
        QCOMPARE(updates::proxiesFor(p, query).value(0).type(), QNetworkProxy::NoProxy);

        p.mode = ProxySettings::Mode::Manual;
        p.url = u"proxy.corp:3128"_s;
        p.username = u"bob"_s;
        const QNetworkProxy manual = updates::proxiesFor(p, query).value(0);
        QCOMPARE(manual.type(), QNetworkProxy::HttpProxy);
        QCOMPARE(manual.hostName(), u"proxy.corp"_s);
        QCOMPARE(manual.port(), 3128);
        QVERIFY(manual.user().isEmpty()); // both given when the proxy asks
        QVERIFY(manual.password().isEmpty());

        p.bypass = {u"api.github.com"_s};
        QCOMPARE(updates::proxiesFor(p, query).value(0).type(), QNetworkProxy::HttpProxy);
        p.bypass = {u"github.com"_s};
        QCOMPARE(updates::proxiesFor(p, query).value(0).type(), QNetworkProxy::NoProxy);
        p.bypass.clear();
        p.url = u"not a proxy"_s;
        QCOMPARE(updates::proxiesFor(p, query).value(0).type(), QNetworkProxy::NoProxy);
    }

    void followsRedirect()
    {
        TinyHttpServer server;
        // Like GitHub: .../releases/latest/download/<asset> redirects to the asset's host.
        server.routes[u"/releases/latest/download/latest.json"_s] =
            {302, {}, "Location: " + server.base().toLatin1() + "/assets/latest.json\r\n"};
        server.routes[u"/assets/latest.json"_s] = {200, latestJson("9.1.0"), "Content-Type: application/json\r\n"};
        network::setProxy([] { ProxySettings p; p.mode = ProxySettings::Mode::None; return p; }());

        UpdateChecker checker;
        checker.setUrl(QUrl(server.base() + u"/releases/latest/download/latest.json"_s));
        bool ok = false;
        const QList<QVariant> args = run(checker, &ok);
        QVERIFY(ok);
        const auto latest = args.value(0).value<updates::Release>();
        QCOMPARE(latest.version.toString(), u"9.1.0"_s);
        QCOMPARE(latest.page.toString(), u"https://github.com/huycn/s3-file-manager/releases/tag/v9.1.0"_s);
        QCOMPARE(args.value(1).toBool(), false);
        QCOMPARE(server.requests.size(), 2);
        QVERIFY(server.requests[0].contains(u"User-Agent: S3FileManager/"_s, Qt::CaseInsensitive));
        QVERIFY(!checker.isRunning());
    }

    void errors()
    {
        network::setProxy([] { ProxySettings p; p.mode = ProxySettings::Mode::None; return p; }());
        TinyHttpServer server;
        server.routes[u"/bad.json"_s] = {200, "<html>rate limited</html>", {}};
        UpdateChecker checker;
        bool ok = true;

        checker.setUrl(QUrl(server.base() + u"/missing.json"_s));
        QCOMPARE(run(checker, &ok).value(0).value<Error>().code, ErrorCode::NotFound);
        QVERIFY(!ok);

        checker.setUrl(QUrl(server.base() + u"/bad.json"_s));
        QCOMPARE(run(checker, &ok).value(0).value<Error>().code, ErrorCode::InvalidArgument);
        QVERIFY(!ok);

        // A server that hangs up without answering. (Not a closed port: connecting to one can hang
        // until the timeout on the macOS runners instead of being refused.)
        server.dropConnections = true;
        checker.setUrl(QUrl(server.base() + u"/latest.json"_s));
        QCOMPARE(run(checker, &ok).value(0).value<Error>().code, ErrorCode::Network);
        QVERIFY(!ok);
    }

    void manualProxyWithPassword()
    {
        TinyHttpServer proxy; // acts as the proxy: sees the absolute URL
        proxy.requiredProxyAuth = "bob:s3cret";
        proxy.routes[u"/latest.json"_s] = {200, latestJson("3.0.0"), {}};
        ProxySettings p;
        p.mode = ProxySettings::Mode::Manual;
        p.url = proxy.base();
        p.username = u"bob"_s;
        network::setProxy(p);
        QVERIFY(network::setProxyPassword(u"s3cret"_s));

        UpdateChecker checker;
        checker.setUrl(QUrl(u"http://updates.invalid/latest.json"_s)); // only the proxy can reach it
        bool ok = false;
        const QList<QVariant> args = run(checker, &ok);
        QVERIFY2(ok, qPrintable(proxy.requests.join(u"\n---\n"_s)));
        QCOMPARE(args.value(0).value<updates::Release>().version.toString(), u"3.0.0"_s);
        QCOMPARE(proxy.requests.size(), 2); // one challenge, then the stored credentials
        QVERIFY(proxy.requests.last().startsWith(u"GET http://updates.invalid/latest.json"_s));
        QVERIFY(proxy.requests.last().contains(u"Proxy-Authorization: Basic "_s + QString::fromLatin1(QByteArray("bob:s3cret").toBase64()),
                                                   Qt::CaseInsensitive));

        // A refused password fails the check instead of asking again and again.
        QVERIFY(network::setProxyPassword(u"wrong"_s));
        proxy.requests.clear();
        run(checker, &ok);
        QVERIFY(!ok);
        QCOMPARE(proxy.requests.size(), 2); // without credentials, then with the stored ones
    }

    void checkIfDue()
    {
        if (!updates::kAvailable)
            QSKIP("built with S3FM_UPDATE_CHECK=OFF");
        network::setProxy([] { ProxySettings p; p.mode = ProxySettings::Mode::None; return p; }());
        TinyHttpServer server;
        server.routes[u"/latest.json"_s] = {200, latestJson("1.0.0"), {}};
        UpdateChecker checker;
        checker.setUrl(QUrl(server.base() + u"/latest.json"_s));
        QSignalSpy checked(&checker, &UpdateChecker::checked);

        updates::setEnabled(false);
        checker.checkIfDue();
        QVERIFY(!checker.isRunning());

        updates::setEnabled(true);
        checker.checkIfDue();
        QVERIFY(checker.isRunning());
        QTRY_COMPARE(checked.size(), 1);
        QCOMPARE(checked.first().value(1).toBool(), true); // automatic
        QVERIFY(QSettings().value(u"updates/lastCheck"_s).toDateTime().isValid());

        checker.checkIfDue(); // just checked: not again for a week
        QVERIFY(!checker.isRunning());
        QCOMPARE(server.requests.size(), 1);
    }
};

QTEST_GUILESS_MAIN(TestUpdateCheck)
#include "tst_updatecheck.moc"
