// Keyboard-only use and screen reader names in every window (task 11.4).

#include "common/AccessibilityAudit.h"
#include "common/MemoryProvider.h"
#include "connections/ConnectionStore.h"
#include "connections/SecretStore.h"
#include "core/LogBuffer.h"
#include "core/ProviderRegistry.h"
#include "providers/local/LocalProvider.h"
#include "providers/s3/AwsSdk.h"
#include "providers/s3/S3BucketService.h"
#include "providers/s3/S3ObjectService.h"
#include "providers/s3/S3Provider.h"
#include "providers/s3/S3Session.h"
#include "providers/s3/S3VersionService.h"
#include "transfer/TransferQueue.h"
#include "ui/CommandPalette.h"
#include "ui/Theme.h"
#include "ui/dialogs/BookmarksDialog.h"
#include "ui/dialogs/BucketPropertiesDialog.h"
#include "ui/dialogs/CompareDialog.h"
#include "ui/dialogs/ConflictDialog.h"
#include "ui/dialogs/ConnectionDialog.h"
#include "ui/dialogs/CreateBucketDialog.h"
#include "ui/dialogs/DeleteBucketDialog.h"
#include "ui/dialogs/LifecycleRuleDialog.h"
#include "ui/dialogs/MultipartUploadsDialog.h"
#include "ui/dialogs/ObjectEditDialog.h"
#include "ui/dialogs/PresignDialog.h"
#include "ui/dialogs/PropertiesDialog.h"
#include "ui/dialogs/RestoreArchiveDialog.h"
#include "ui/dialogs/SearchDialog.h"
#include "ui/dialogs/SettingsDialog.h"
#include "ui/dialogs/ShortcutsDialog.h"
#include "ui/dialogs/SseKeyDialog.h"
#include "ui/dialogs/SyncDialog.h"
#include "ui/dialogs/TargetDialog.h"
#include "ui/dialogs/VersionHistoryDialog.h"
#include "ui/dialogs/ViewerDialog.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/panel/PanelWidget.h"

#include <QAction>
#include <QApplication>
#include <QLineEdit>
#include <QAbstractButton>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <cmath>
#include <functional>
#include <memory>

using namespace s3fm;
using namespace s3fm::test;
using namespace Qt::StringLiterals;

using Factory = std::function<std::unique_ptr<QWidget>()>;
Q_DECLARE_METATYPE(Factory)

class TestAccessibility : public QObject
{
    Q_OBJECT

    AwsSdkGuard m_sdk;
    QTemporaryDir m_tmp;
    ProviderRegistry m_registry;
    std::shared_ptr<MemorySecretStore> m_secrets = std::make_shared<MemorySecretStore>();
    std::unique_ptr<ConnectionStore> m_connections;
    std::unique_ptr<TransferQueue> m_transfers;
    std::shared_ptr<S3Provider> m_s3; // an endpoint nothing listens on: requests fail fast

    QString file() const { return m_tmp.filePath(QStringLiteral("file.txt")); }
    Location localDir() const { return Location::local(m_tmp.path()); }
    Location object() const
    {
        return Location::s3(QStringLiteral("c"), QStringLiteral("b"), QStringLiteral("k.txt"));
    }

    // Names and mnemonics everywhere; Tab must reach every control unless `tabReach` is false
    // (the main window: Tab switches between the panels there, see mainWindowPanes()).
    static void audit(QWidget* w, bool tabReach = true)
    {
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w));
        QTest::qWait(50); // let queued layout and population settle
        const QStringList unnamed = unnamedWidgets(w);
        const QStringList noBuddy = labelsWithoutBuddy(w);
        const QStringList unreachable = tabReach ? unreachableByTab(w) : QStringList();
        QVERIFY2(unnamed.isEmpty(), qPrintable(u"no accessible name:\n  "_s + unnamed.join(u"\n  "_s)));
        QVERIFY2(noBuddy.isEmpty(), qPrintable(u"mnemonic without buddy:\n  "_s + noBuddy.join(u"\n  "_s)));
        QVERIFY2(unreachable.isEmpty(),
                 qPrintable(u"not reachable with Tab:\n  "_s + unreachable.join(u"\n  "_s)));
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("s3fm-tests"));
        QFile f(file());
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{\"a\": 1}\n");
        f.close();
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        m_connections = std::make_unique<ConnectionStore>(m_secrets, m_tmp.filePath(QStringLiteral("c.ini")));
        m_transfers = std::make_unique<TransferQueue>(&m_registry);
        ConnectionProfile p = ConnectionProfile::fromPreset(ConnectionProfile::Preset::MinIO);
        p.id = QStringLiteral("c");
        p.name = QStringLiteral("Test");
        p.endpoint = QStringLiteral("http://127.0.0.1:1");
        p.credentialSource = ConnectionProfile::CredentialSource::Anonymous;
        p.connectTimeoutMs = 200;
        p.requestTimeoutMs = 200;
        m_s3 =
            std::make_shared<S3Provider>(std::make_shared<S3Session>(p, [] { return ConnectionSecret{}; }));
    }

    void windows_data()
    {
        QTest::addColumn<Factory>("make");
        auto add = [](const char* name, Factory f) { QTest::newRow(name) << f; };
        add("MainWindow", [this] {
            auto w = std::make_unique<MainWindow>(&m_registry, m_connections.get(), m_transfers.get());
            for (QDockWidget* dock : w->findChildren<QDockWidget*>())
                dock->show();
            return w;
        });
        add("Bookmarks", [this] {
            return std::make_unique<BookmarksDialog>(QList<Bookmark>{{QStringLiteral("Home"), localDir()}});
        });
        add("BucketProperties", [this] {
            return std::make_unique<BucketPropertiesDialog>(std::make_shared<S3BucketService>(m_s3),
                                                            QStringLiteral("b"));
        });
        add("Compare", [] { return std::make_unique<CompareDialog>(CompareOptions{}); });
        add("Conflict", [this] {
            ConflictInfo info;
            info.source = LocalProvider::entryFromFileInfo(QFileInfo(file()));
            info.destination = info.source;
            return std::make_unique<ConflictDialog>(info);
        });
        add("Connections", [this] { return std::make_unique<ConnectionDialog>(m_connections.get()); });
        add("CreateBucket",
            [] { return std::make_unique<CreateBucketDialog>(true, QStringLiteral("us-east-1")); });
        add("DeleteBucket", [] {
            S3BucketService::Contents c;
            c.objects = true;
            return std::make_unique<DeleteBucketDialog>(QStringLiteral("b"), c);
        });
        add("LifecycleRule", [] { return std::make_unique<LifecycleRuleDialog>(); });
        add("MultipartUploads", [this] {
            return std::make_unique<MultipartUploadsDialog>(std::make_shared<S3VersionService>(m_s3),
                                                            QStringLiteral("b"));
        });
        add("ObjectEdit", [] { return std::make_unique<ObjectEditDialog>(QStringLiteral("k.txt")); });
        add("Presign", [this] {
            return std::make_unique<PresignDialog>(std::make_shared<S3ObjectService>(m_s3), object());
        });
        add("Properties", [this] {
            return std::make_unique<PropertiesDialog>(&m_registry,
                                                      LocalProvider::entryFromFileInfo(QFileInfo(file())));
        });
        add("RestoreArchive",
            [] { return std::make_unique<RestoreArchiveDialog>(QStringLiteral("k.txt"), QString()); });
        add("Search", [this] { return std::make_unique<SearchDialog>(localDir(), SearchCriteria{}); });
        add("Settings", [] { return std::make_unique<SettingsDialog>(); });
        add("Settings (transfers)", [] {
            auto d = std::make_unique<SettingsDialog>();
            d->setCurrentPage(SettingsDialog::Page::Transfers);
            return d;
        });
        add("Settings (network)", [] {
            auto d = std::make_unique<SettingsDialog>();
            d->setCurrentPage(SettingsDialog::Page::Network);
            d->findChild<QAbstractButton*>(u"proxyManual"_s)->click();
            d->findChild<QLineEdit*>(u"proxyUser"_s)->setText(u"user"_s); // enables the password
            return d;
        });
        add("Shortcuts", [] {
            ShortcutsDialog::Command c;
            c.id = QStringLiteral("copy");
            c.text = QStringLiteral("Copy");
            c.category = QStringLiteral("File");
            c.defaults = {QKeySequence(Qt::Key_F5)};
            return std::make_unique<ShortcutsDialog>(QList<ShortcutsDialog::Command>{c}, ShortcutMap{},
                                                     QList<ShortcutsDialog::FixedKey>{});
        });
        add("SseKey", [this] {
            return std::make_unique<SseKeyDialog>(m_connections.get(), QStringLiteral("c"),
                                                  QStringLiteral("b"));
        });
        add("Sync", [this] {
            return std::make_unique<SyncDialog>(&m_registry, localDir(), localDir(), SyncOptions{});
        });
        add("Target", [] {
            return std::make_unique<TargetDialog>(QStringLiteral("Copy"), QStringLiteral("Copy to:"),
                                                  QStringLiteral("/tmp"));
        });
        add("VersionHistory", [this] {
            return std::make_unique<VersionHistoryDialog>(std::make_shared<S3VersionService>(m_s3), object());
        });
        add("Viewer", [this] { return std::make_unique<ViewerDialog>(file(), QStringLiteral("file.txt")); });
    }

    void windows()
    {
        QFETCH(Factory, make);
        const std::unique_ptr<QWidget> w = make();
        audit(w.get(), !qobject_cast<MainWindow*>(w.get()));
    }

    // Ctrl+F6 / Ctrl+Shift+F6 go round the active panel and the shown docks; Tab reaches
    // everything inside each dock.
    void mainWindowPanes()
    {
        MainWindow window(&m_registry, m_connections.get(), m_transfers.get());
        const auto docks = window.findChildren<QDockWidget*>();
        QCOMPARE(docks.size(), 3);
        for (QDockWidget* dock : docks)
            dock->show();
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.activePanel()->focusView();
        QAction* next = window.action(QStringLiteral("nextPane"));
        QAction* previous = window.action(QStringLiteral("previousPane"));
        QVERIFY(next && previous);
        QCOMPARE(next->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_F6));

        auto paneOfFocus = [&]() -> QWidget* {
            QWidget* f = QApplication::focusWidget();
            for (QDockWidget* dock : docks) {
                if (f && dock->isAncestorOf(f))
                    return dock;
            }
            QWidget* panel = window.activePanel();
            return f && panel->isAncestorOf(f) ? panel : nullptr;
        };
        QSet<QWidget*> visited;
        for (int i = 0; i < 4; ++i) {
            QWidget* pane = paneOfFocus();
            QVERIFY2(pane, "focus outside the panel and the docks");
            QVERIFY2(!visited.contains(pane), "a pane was visited twice in one round");
            visited.insert(pane);
            next->trigger();
        }
        QCOMPARE(paneOfFocus(), static_cast<QWidget*>(window.activePanel())); // round trip
        previous->trigger(); // backwards from the panel: the last pane, the log
        QCOMPARE(paneOfFocus()->objectName(), QStringLiteral("logDock"));
        next->trigger();
        QCOMPARE(paneOfFocus(), static_cast<QWidget*>(window.activePanel()));

        for (QDockWidget* dock : docks) {
            const QStringList unreachable = unreachableByTab(dock);
            QVERIFY2(unreachable.isEmpty(),
                     qPrintable(u"not reachable with Tab:\n  "_s + unreachable.join(u"\n  "_s)));
        }
    }

    void commandPalette()
    {
        MainWindow window(&m_registry, m_connections.get(), m_transfers.get());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        CommandPalette palette(&window);
        audit(&palette);
    }

    // WCAG contrast ratio of two colours.
    static double contrast(const QColor& a, const QColor& b)
    {
        auto luminance = [](const QColor& c) {
            auto channel = [](double v) {
                return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
            };
            return 0.2126 * channel(c.redF()) + 0.7152 * channel(c.greenF()) + 0.0722 * channel(c.blueF());
        };
        const double la = luminance(a), lb = luminance(b);
        return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
    }

    // The system's light or dark palette (Breeze's colours here): the meaningful colours stay
    // readable (4.5:1) on both, also in a widget that follows palette changes.
    void colorSchemes_data()
    {
        QTest::addColumn<QColor>("window");
        QTest::addColumn<QColor>("base");
        QTest::addColumn<QColor>("text");
        QTest::addColumn<bool>("dark");
        QTest::newRow("dark") << QColor(0x20, 0x23, 0x26) << QColor(0x14, 0x16, 0x18)
                              << QColor(0xfc, 0xfc, 0xfc) << true;
        QTest::newRow("light") << QColor(0xef, 0xf0, 0xf1) << QColor(Qt::white) << QColor(0x23, 0x26, 0x27)
                               << false;
    }

    void colorSchemes()
    {
        QFETCH(QColor, window);
        QFETCH(QColor, base);
        QFETCH(QColor, text);
        QFETCH(bool, dark);
        QLabel label(u"error"_s);
        theme::useErrorText(&label);
        QPalette system;
        system.setColor(QPalette::Window, window);
        system.setColor(QPalette::Base, base);
        for (QPalette::ColorRole r : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
            system.setColor(r, text);
        QApplication::setPalette(system); // as when the system switches
        const QPalette pal = QGuiApplication::palette();
        QCOMPARE(theme::isDark(pal), dark);
        QTRY_COMPARE(label.palette().color(QPalette::WindowText),
                     theme::errorText(pal)); // may arrive by event

        QList<QColor> colors{theme::errorText(pal), theme::warningText(pal)};
        for (CompareState s :
             {CompareState::Unique, CompareState::Newer, CompareState::Older, CompareState::Different})
            colors << theme::compareColor(s, pal);
        for (const QColor& c : std::as_const(colors)) {
            QVERIFY2(contrast(c, pal.color(QPalette::Base)) >= 4.5, qPrintable(c.name()));
            QVERIFY2(contrast(c, pal.color(QPalette::Window)) >= 4.5, qPrintable(c.name()));
        }
        QVERIFY(contrast(theme::errorBannerText(pal), theme::errorBannerBackground(pal)) >= 4.5);
    }

    void cleanupTestCase() { QApplication::setPalette(QPalette()); }
};

QTEST_MAIN(TestAccessibility)
#include "tst_accessibility.moc"
