// Update check in the UI: the General settings option, Help > Check for Updates, and what the
// window tells the user (connections/UpdateCheck.h does the checking; tst_updatecheck tests it).

#include "common/TinyHttpServer.h"
#include "connections/NetworkSettings.h"
#include "connections/UpdateCheck.h"
#include "core/ProviderRegistry.h"
#include "providers/local/LocalProvider.h"
#include "ui/dialogs/SettingsDialog.h"
#include "ui/mainwindow/MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTest>
#include <QTimer>

#include <functional>

using namespace s3fm;
using namespace Qt::StringLiterals;

class TestUpdateUi : public QObject
{
    Q_OBJECT

    ProviderRegistry m_registry;

    static QByteArray latestJson(const QString& version)
    {
        return "{\"version\":\"" + version.toLatin1()
               + "\",\"page\":\"https://github.com/huycn/s3-file-manager/releases/tag/v" + version.toLatin1() + "\"}";
    }

    // Closes every modal dialog that opens while `run` waits, keeping their texts.
    struct ModalCatcher
    {
        QStringList texts;
        QTimer timer;
        ModalCatcher()
        {
            timer.setInterval(20);
            QObject::connect(&timer, &QTimer::timeout, [this] {
                if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                    texts << box->windowTitle() + u": "_s + box->text();
                    box->reject();
                }
            });
            timer.start();
        }
    };

    static QMessageBox* updateBox(MainWindow& window)
    {
        return window.findChild<QMessageBox*>(u"updateAvailable"_s);
    }

private slots:
    void initTestCase()
    {
        if (!updates::kAvailable)
            QSKIP("built with S3FM_UPDATE_CHECK=OFF");
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(u"s3fm-tests"_s);
        QCoreApplication::setApplicationName(u"tst_updateui"_s);
        QSettings().clear();
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        ProxySettings direct;
        direct.mode = ProxySettings::Mode::None; // not the machine's proxy variables
        network::setProxy(direct);
    }

    void cleanup() { QSettings().clear(); }

    void settingsOption()
    {
        {
            SettingsDialog dialog;
            auto* box = dialog.findChild<QCheckBox*>(u"checkUpdates"_s);
            QVERIFY(box);
            QVERIFY(box->isChecked()); // on by default
            QVERIFY(dialog.checkForUpdates());
        }
        MainWindow window(&m_registry);
        const auto change = [&](bool on) {
            bool seen = false;
            QTimer::singleShot(0, [&] {
                auto* dialog = qobject_cast<SettingsDialog*>(QApplication::activeModalWidget());
                if (!dialog)
                    return;
                seen = true;
                QCOMPARE(dialog->currentPage(), SettingsDialog::Page::General);
                dialog->findChild<QCheckBox*>(u"checkUpdates"_s)->setChecked(on);
                dialog->accept();
            });
            window.action(u"settings"_s)->trigger();
            QVERIFY(seen);
        };
        change(false);
        QVERIFY(!updates::enabled());
        QCOMPARE(QSettings().value(u"updates/check"_s).toBool(), false);
        change(true);
        QVERIFY(updates::enabled());
    }

    void helpMenu()
    {
        MainWindow window(&m_registry);
        QAction* action = window.action(u"checkForUpdates"_s);
        QVERIFY(action);
        QCOMPARE(window.menuOf(u"checkForUpdates"_s), u"Help"_s);
        QVERIFY(window.updateChecker());
        // Windows only check on their own after startUpdateChecks() (main() calls it).
        QVERIFY(!window.updateChecker()->isRunning());
    }

    void newerVersion_data()
    {
        QTest::addColumn<bool>("automatic");
        QTest::newRow("Help menu") << false;
        QTest::newRow("weekly") << true;
    }

    void newerVersion()
    {
        QFETCH(bool, automatic);
        TinyHttpServer server;
        server.routes[u"/latest.json"_s] = {200, latestJson(u"99.0.0"_s), {}};
        MainWindow window(&m_registry);
        window.updateChecker()->setUrl(QUrl(server.base() + u"/latest.json"_s));
        ModalCatcher modal;
        automatic ? window.updateChecker()->check(true) : window.action(u"checkForUpdates"_s)->trigger();
        QTRY_VERIFY(updateBox(window) && updateBox(window)->isVisible());
        QMessageBox* box = updateBox(window);
        QVERIFY(!box->isModal()); // does not block the window
        QVERIFY(box->text().contains(u"99.0.0"_s));
        QVERIFY(box->text().contains(updates::currentVersion().toString()));
        QVERIFY(box->findChild<QPushButton*>(u"openReleasePage"_s));
        QVERIFY(modal.texts.isEmpty());
        box->close();
        QTRY_VERIFY(!updateBox(window)); // deleted on close
    }

    void upToDate_data()
    {
        QTest::addColumn<bool>("automatic");
        QTest::newRow("Help menu") << false;
        QTest::newRow("weekly") << true;
    }

    void upToDate()
    {
        QFETCH(bool, automatic);
        TinyHttpServer server;
        server.routes[u"/latest.json"_s] = {200, latestJson(updates::currentVersion().toString()), {}};
        MainWindow window(&m_registry);
        window.updateChecker()->setUrl(QUrl(server.base() + u"/latest.json"_s));
        ModalCatcher modal;
        automatic ? window.updateChecker()->check(true) : window.action(u"checkForUpdates"_s)->trigger();
        QTRY_VERIFY(!window.updateChecker()->isRunning());
        QTest::qWait(100);
        QVERIFY(!updateBox(window));
        // Asked for: "you have the latest version"; the weekly check says nothing.
        QCOMPARE(modal.texts.size(), automatic ? 0 : 1);
        if (!automatic)
            QVERIFY(modal.texts.first().contains(updates::currentVersion().toString()));
    }

    void failure_data()
    {
        QTest::addColumn<bool>("automatic");
        QTest::newRow("Help menu") << false;
        QTest::newRow("weekly") << true;
    }

    void failure()
    {
        QFETCH(bool, automatic);
        TinyHttpServer server; // no route: 404
        MainWindow window(&m_registry);
        window.updateChecker()->setUrl(QUrl(server.base() + u"/latest.json"_s));
        ModalCatcher modal;
        automatic ? window.updateChecker()->check(true) : window.action(u"checkForUpdates"_s)->trigger();
        QTRY_VERIFY(!window.updateChecker()->isRunning());
        QTest::qWait(100);
        // Only a check the user asked for reports the error; the weekly one tries again later.
        QCOMPARE(modal.texts.size(), automatic ? 0 : 1);
        QVERIFY(!updateBox(window));
    }
};

QTEST_MAIN(TestUpdateUi)
#include "tst_updateui.moc"
