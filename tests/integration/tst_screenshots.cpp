// The screenshots of the README (docs/screenshots/*.png), taken against MinIO with made-up
// content. Skips unless S3FM_SCREENSHOT_DIR is set:
//
//   scripts/dev-minio.sh start && eval "$(scripts/dev-minio.sh env)"
//   S3FM_SCREENSHOT_DIR=$PWD/docs/screenshots S3FM_SCREENSHOT_WORKDIR=/tmp/demo
//   QT_QPA_PLATFORM=offscreen build/debug/tests/integration/tst_screenshots  (with both variables)
//
// S3FM_SCREENSHOT_WORKDIR holds the local side (it shows in the address bar; default: a
// "demo" folder in the temp directory). The buckets stay in MinIO and are reused.

#include "common/S3TestEnv.h"
#include "connections/ConnectionStore.h"
#include "connections/SecretStore.h"
#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "providers/local/LocalProvider.h"
#include "providers/s3/AwsSdk.h"
#include "providers/s3/S3BucketService.h"
#include "providers/s3/S3Provider.h"
#include "providers/s3/S3RootProvider.h"
#include "providers/s3/S3Session.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/panel/PanelView.h"
#include "ui/panel/PanelWidget.h"
#include "ui/docks/QuickViewDock.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

using namespace s3fm;
using namespace Qt::StringLiterals;

namespace {

const QString kConnection = u"prod"_s;
const QString kBucket = u"acme-website"_s;

QByteArray filler(int size, char seed)
{
    QByteArray data(size, ' ');
    for (int i = 0; i < size; ++i)
        data[i] = char('a' + (i * 7 + seed) % 26);
    return data;
}

// The local copy of the website; the bucket holds the deployed (older) version.
struct File
{
    QString path;
    QByteArray local;  // empty: not on the local side
    QByteArray remote; // empty: not in the bucket
};

QList<File> files()
{
    const QByteArray index = "<!doctype html>\n<title>Acme</title>\n" + filler(5800, 1);
    const QByteArray config = "{\n  \"site\": \"Acme Rockets\",\n  \"language\": \"en\",\n  \"cdn\": {\n"
                              "    \"enabled\": true,\n    \"ttl\": 86400,\n    \"origins\": [\"eu-west-1\", \"us-east-1\"]\n"
                              "  },\n  \"analytics\": {\"provider\": \"plausible\", \"sampleRate\": 0.25},\n"
                              "  \"features\": [\"search\", \"newsletter\", \"dark-mode\"],\n  \"version\": 42\n}\n";
    return {
        {u"index.html"_s, index, index},
        {u"about.html"_s, filler(3400, 2), filler(3400, 2)},
        {u"pricing.html"_s, filler(8100, 3), filler(7900, 3)},
        {u"404.html"_s, filler(1200, 4), filler(1200, 4)},
        {u"robots.txt"_s, "User-agent: *\nAllow: /\n", "User-agent: *\nAllow: /\n"},
        {u"feed.txt"_s, filler(2300, 5), filler(2100, 5)},
        {u"site.json"_s, config, config},
        {u"favicon.ico"_s, filler(15086, 6), filler(15086, 6)},
        {u"css/main.css"_s, filler(24100, 7), filler(23500, 7)},
        {u"js/app.js"_s, filler(61200, 8), filler(61200, 8)},
        {u"images/hero.jpg"_s, filler(412000, 9), filler(412000, 9)},
        {u"images/logo.svg"_s, filler(5100, 10), filler(5100, 10)},
        {u"blog/launch-day.html"_s, filler(9600, 11), {}},
        {u"downloads/brochure.pdf"_s, filler(1830000, 12), filler(1830000, 12)},
        {u"old-banner.png"_s, {}, filler(88000, 13)},
        {u"README.md"_s, "# Acme website\n\nStatic site, deployed to S3.\n", {}},
    };
}

} // namespace

class TestScreenshots : public QObject
{
    Q_OBJECT

    test::S3TestEnv m_env;
    QString m_out = qEnvironmentVariable("S3FM_SCREENSHOT_DIR");
    QString m_work;
    std::unique_ptr<AwsSdkGuard> m_sdk;
    QTemporaryDir m_tmp;
    std::unique_ptr<ConnectionStore> m_store;
    std::shared_ptr<S3Provider> m_s3;
    ProviderRegistry m_registry;

    static bool waitIdle(PanelWidget* panel)
    {
        return QTest::qWaitFor([&] { return !panel->model()->isLoading(); }, 15000);
    }

    void save(QWidget* w, const QString& name)
    {
        QVERIFY(w->grab().save(m_out + u'/' + name));
    }

    // A window with the website on the left and the bucket on the right.
    std::unique_ptr<MainWindow> window()
    {
        auto w = std::make_unique<MainWindow>(&m_registry, m_store.get());
        w->resize(1280, 720);
        w->show();
        w->leftPanel()->setLocation(Location::local(m_work), Location::local(m_work + u"/site.json"_s));
        w->rightPanel()->setLocation(Location::s3(kConnection, kBucket));
        if (!waitIdle(w->leftPanel()) || !waitIdle(w->rightPanel()))
            return nullptr;
        w->setActivePanel(w->leftPanel());
        return w;
    }

    // Grabs the dialog `trigger` opens once it has had `settle` ms to load, then closes it.
    void saveDialog(MainWindow& w, QAction* trigger, const QString& name, int settle = 1500)
    {
        bool saved = false;
        QTimer::singleShot(settle, [&] {
            if (QWidget* modal = QApplication::activeModalWidget()) {
                save(modal, name);
                saved = true;
                modal->close();
            }
        });
        trigger->trigger();
        QVERIFY2(saved, qPrintable(name));
        Q_UNUSED(w);
    }

private slots:
    void initTestCase()
    {
        if (m_out.isEmpty())
            QSKIP("S3FM_SCREENSHOT_DIR not set");
        S3FM_REQUIRE_S3(m_env);
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(u"s3fm-tests"_s);
        QCoreApplication::setApplicationName(u"tst_screenshots"_s);
        QSettings().clear();
        QApplication::setStyle(QStyleFactory::create(u"Fusion"_s));
        QVERIFY(QDir().mkpath(m_out));
        m_sdk = std::make_unique<AwsSdkGuard>();

        m_store = std::make_unique<ConnectionStore>(std::make_shared<MemorySecretStore>(),
                                                    m_tmp.filePath(u"connections.ini"_s));
        ConnectionProfile p = m_env.profile(kConnection);
        p.name = u"Acme Production"_s;
        QVERIFY(m_store->save(p, ConnectionSecret{m_env.secretKey, {}}));
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        m_registry.setS3RootProvider(std::make_shared<S3RootProvider>(m_store.get()));
        const QString secret = m_env.secretKey;
        m_s3 = std::make_shared<S3Provider>(std::make_shared<S3Session>(
            p, [secret] { return Result<ConnectionSecret>(ConnectionSecret{secret, {}}); }));
        m_registry.setS3Factory([this](const QString& id) -> std::shared_ptr<Provider> {
            return id == kConnection ? m_s3 : nullptr;
        });

        // The bucket and a few more for the bucket list (already there from an earlier run: fine).
        S3BucketService buckets(m_s3);
        for (const QString& name : {kBucket, u"acme-backups"_s, u"acme-logs"_s, u"acme-media-archive"_s}) {
            NewBucket spec;
            spec.name = name;
            (void)buckets.createBucket(spec);
        }

        // The deployed site first, so the local files are the newer ones.
        m_work = qEnvironmentVariable("S3FM_SCREENSHOT_WORKDIR", QDir::tempPath() + u"/demo"_s) + u"/acme-website"_s;
        QDir(m_work).removeRecursively();
        {   // Objects of an earlier run go first.
            OperationContext ctx;
            const auto listed = m_s3->listAll(Location::s3(kConnection, kBucket), ctx);
            QVERIFY(listed);
            EntryList old;
            for (const Entry& e : listed.value())
                old.push_back(e);
            if (!old.isEmpty())
                QVERIFY(m_s3->remove(old, ctx));
        }
        const QString staging = m_tmp.filePath(u"upload"_s);
        for (const File& f : files()) {
            if (f.remote.isEmpty())
                continue;
            QFile out(staging);
            QVERIFY(out.open(QIODevice::WriteOnly | QIODevice::Truncate));
            out.write(f.remote);
            out.close();
            OperationContext ctx;
            const auto r = m_s3->upload(staging, Location::s3(kConnection, kBucket, f.path), ctx);
            QVERIFY2(r, r ? "" : qPrintable(r.error().toString()));
        }
        QTest::qWait(2100); // newer by more than the compare tolerance
        for (const File& f : files()) {
            if (f.local.isEmpty())
                continue;
            const QString path = m_work + u'/' + f.path;
            QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
            QFile out(path);
            QVERIFY(out.open(QIODevice::WriteOnly));
            out.write(f.local);
        }
    }

    void cleanupTestCase()
    {
        m_registry.clear();
        m_s3.reset();
        m_sdk.reset();
    }

    void mainWindow()
    {
        auto w = window();
        QVERIFY(w);
        PanelWidget* left = w->leftPanel();
        // Two files selected with Insert, the cursor below them.
        left->setLocation(Location::local(m_work), Location::local(m_work + u"/index.html"_s));
        QVERIFY(waitIdle(left));
        left->focusView();
        QTest::keyClick(left->view(), Qt::Key_Insert);
        QTest::keyClick(left->view(), Qt::Key_Insert);
        QTest::qWait(300);
        save(w.get(), u"main.png"_s);
    }

    void compare()
    {
        auto w = window();
        QVERIFY(w);
        bool finished = false;
        connect(w.get(), &MainWindow::compareFinished, this, [&] { finished = true; });
        w->comparePanelsWith(CompareOptions{});
        QTRY_VERIFY_WITH_TIMEOUT(finished, 15000);
        QTest::qWait(300);
        save(w.get(), u"compare.png"_s);
    }

    void quickViewDark()
    {
        QPalette dark;
        dark.setColor(QPalette::Window, QColor(0x2b, 0x2b, 0x2b));
        dark.setColor(QPalette::WindowText, QColor(0xe6, 0xe6, 0xe6));
        dark.setColor(QPalette::Base, QColor(0x1e, 0x1e, 0x1e));
        dark.setColor(QPalette::AlternateBase, QColor(0x26, 0x26, 0x26));
        dark.setColor(QPalette::Text, QColor(0xe6, 0xe6, 0xe6));
        dark.setColor(QPalette::Button, QColor(0x35, 0x35, 0x35));
        dark.setColor(QPalette::ButtonText, QColor(0xe6, 0xe6, 0xe6));
        dark.setColor(QPalette::Highlight, QColor(0x2f, 0x6f, 0xb3));
        dark.setColor(QPalette::HighlightedText, Qt::white);
        dark.setColor(QPalette::ToolTipBase, QColor(0x35, 0x35, 0x35));
        dark.setColor(QPalette::ToolTipText, QColor(0xe6, 0xe6, 0xe6));
        dark.setColor(QPalette::PlaceholderText, QColor(0x9a, 0x9a, 0x9a));
        dark.setColor(QPalette::Mid, QColor(0x45, 0x45, 0x45));
        dark.setColor(QPalette::Disabled, QPalette::Text, QColor(0x80, 0x80, 0x80));
        dark.setColor(QPalette::Disabled, QPalette::WindowText, QColor(0x80, 0x80, 0x80));
        dark.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0x80, 0x80, 0x80));
        const QPalette light = QApplication::palette();
        QApplication::setPalette(dark);

        auto w = window();
        QVERIFY(w);
        w->quickViewDock()->show();
        QTest::qWait(1000);
        save(w.get(), u"quick-view-dark.png"_s);
        w.reset();
        QApplication::setPalette(light);
    }

    void properties()
    {
        auto w = window();
        QVERIFY(w);
        PanelWidget* right = w->rightPanel();
        right->setLocation(Location::s3(kConnection, kBucket, u"images/"_s),
                           Location::s3(kConnection, kBucket, u"images/hero.jpg"_s));
        QVERIFY(waitIdle(right));
        w->setActivePanel(right);
        QTest::qWait(300);
        saveDialog(*w, w->action(u"properties"_s), u"properties.png"_s);
    }

    void connections()
    {
        auto w = window();
        QVERIFY(w);
        saveDialog(*w, w->action(u"connections"_s), u"connections.png"_s, 800);
    }
};

QTEST_MAIN(TestScreenshots)
#include "tst_screenshots.moc"
