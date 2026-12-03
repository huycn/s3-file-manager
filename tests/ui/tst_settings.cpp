// The consolidated settings dialog (task 11.6): pages, proxy fields and validation, and how the
// main window applies and stores what was chosen.

#include "connections/NetworkSettings.h"
#include "connections/SecretStore.h"
#include "core/ProviderRegistry.h"
#include "providers/local/LocalProvider.h"
#include "transfer/TransferQueue.h"
#include "ui/dialogs/SettingsDialog.h"
#include "ui/mainwindow/MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTest>
#include <QTimer>

#include <functional>

using namespace s3fm;
using namespace Qt::StringLiterals;

class TestSettings : public QObject
{
    Q_OBJECT

    ProviderRegistry m_registry;
    std::shared_ptr<MemorySecretStore> m_secrets = std::make_shared<MemorySecretStore>();

    static QString secret(MemorySecretStore& store)
    {
        const auto r = store.read(QString::fromLatin1(ProxySettings::kSecretKey));
        return r ? r.value() : QString();
    }

    // Triggers `action` and lets `edit` change the dialog it opens; accepts it if `accept`.
    static SettingsDialog::Page runDialog(QAction* action, const std::function<void(SettingsDialog*)>& edit,
                                          bool accept = true)
    {
        SettingsDialog::Page page = SettingsDialog::Page::General;
        bool seen = false;
        QTimer::singleShot(0, [&] {
            auto* dialog = qobject_cast<SettingsDialog*>(QApplication::activeModalWidget());
            if (!dialog)
                return;
            seen = true;
            page = dialog->currentPage();
            edit(dialog);
            accept ? dialog->accept() : dialog->reject();
        });
        action->trigger();
        [&] { QVERIFY(seen); }();
        return page;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        // Windows keeps settings in the registry, and QSettings cannot use it without these.
        QCoreApplication::setOrganizationName(u"s3fm-tests"_s);
        QCoreApplication::setApplicationName(u"tst_settings"_s);
        QSettings().clear();
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        network::setSecretStore(m_secrets);
    }

    void cleanup()
    {
        QSettings().clear();
        network::setProxy({});
        QVERIFY(network::setProxyPassword({}));
    }

    void proxyFields()
    {
        SettingsDialog dialog;
        dialog.setCurrentPage(SettingsDialog::Page::Network);
        QCOMPARE(dialog.currentPage(), SettingsDialog::Page::Network);
        auto* manual = dialog.findChild<QRadioButton*>(u"proxyManual"_s);
        auto* url = dialog.findChild<QLineEdit*>(u"proxyUrl"_s);
        auto* user = dialog.findChild<QLineEdit*>(u"proxyUser"_s);
        auto* password = dialog.findChild<QLineEdit*>(u"proxyPassword"_s);
        auto* bypass = dialog.findChild<QLineEdit*>(u"proxyBypass"_s);
        auto* error = dialog.findChild<QLabel*>(u"proxyError"_s);
        QPushButton* ok = dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        QVERIFY(dialog.findChild<QRadioButton*>(u"proxySystem"_s)->isChecked()); // the default
        QVERIFY(!url->isEnabled());
        QVERIFY(ok->isEnabled());

        manual->click(); // without an address: refused, and said why
        QVERIFY(url->isEnabled());
        QVERIFY(!ok->isEnabled());
        QVERIFY(!error->isHidden());
        QVERIFY(!password->isEnabled()); // no user name yet
        url->setText(u"proxy.corp:3128"_s);
        QVERIFY(ok->isEnabled());
        QVERIFY(error->isHidden());
        url->setText(u"http://bob@proxy.corp:3128"_s);
        QVERIFY(!ok->isEnabled());
        url->setText(u"http://proxy.corp:3128"_s);
        user->setText(u"bob"_s);
        QVERIFY(password->isEnabled());
        bypass->setText(u"localhost; .corp  10.0.0.1"_s);

        const ProxySettings p = dialog.proxy();
        QCOMPARE(p.mode, ProxySettings::Mode::Manual);
        QCOMPARE(p.url, u"http://proxy.corp:3128"_s);
        QCOMPARE(p.username, u"bob"_s);
        QCOMPARE(p.bypass, QStringList({u"localhost"_s, u".corp"_s, u"10.0.0.1"_s}));
        QVERIFY(!dialog.proxyPassword()); // not typed: unchanged
        QTest::keyClicks(password, u"pw"_s);
        QCOMPARE(dialog.proxyPassword().value_or(u"-"_s), u"pw"_s);

        dialog.findChild<QRadioButton*>(u"proxyNone"_s)->click(); // fields kept, not validated
        QVERIFY(ok->isEnabled());
        QCOMPARE(dialog.proxy().mode, ProxySettings::Mode::None);
        QCOMPARE(dialog.proxy().url, u"http://proxy.corp:3128"_s);
    }

    void transferPage()
    {
        MainWindow window(&m_registry);
        // Transfers > Settings… opens the dialog on its Transfers page; the change applies at once
        // and is stored.
        const auto page = runDialog(window.action(u"transferSettings"_s), [](SettingsDialog* d) {
            d->findChild<QSpinBox*>(u"maxJobs"_s)->setValue(7);
        });
        QCOMPARE(page, SettingsDialog::Page::Transfers);
        QCOMPARE(window.transferQueue()->settings().maxJobs, 7);
        QSettings settings;
        TransferSettings stored;
        stored.load(settings);
        QCOMPARE(stored.maxJobs, 7);
        // Cancel changes nothing; File > Settings… opens on the General page.
        const auto general = runDialog(
            window.action(u"settings"_s),
            [](SettingsDialog* d) { d->findChild<QSpinBox*>(u"maxJobs"_s)->setValue(2); }, false);
        QCOMPARE(general, SettingsDialog::Page::General);
        QCOMPARE(window.transferQueue()->settings().maxJobs, 7);
    }

    void proxyAppliedAndStored()
    {
        MainWindow window(&m_registry);
        const quint64 before = network::proxyGeneration();
        runDialog(window.action(u"settings"_s), [](SettingsDialog* d) {
            d->findChild<QRadioButton*>(u"proxyManual"_s)->click();
            d->findChild<QLineEdit*>(u"proxyUrl"_s)->setText(u"http://proxy.corp:3128"_s);
            d->findChild<QLineEdit*>(u"proxyUser"_s)->setText(u"bob"_s);
            QTest::keyClicks(d->findChild<QLineEdit*>(u"proxyPassword"_s), u"pw"_s);
        });
        QCOMPARE(network::proxy().mode, ProxySettings::Mode::Manual);
        QCOMPARE(network::proxy().username, u"bob"_s);
        QVERIFY(network::proxyGeneration() != before); // sessions rebuild their clients
        QCOMPARE(secret(*m_secrets), u"pw"_s);         // the password went to the keychain...
        QSettings settings;
        ProxySettings stored;
        stored.load(settings);
        QCOMPARE(stored, network::proxy());
        for (const QString& key : settings.allKeys()) // ...and not into the settings
            QVERIFY2(settings.value(key).toString() != u"pw"_s, qPrintable(key));

        // Reopened: the password is not shown, only that one is stored; leaving it alone keeps it.
        runDialog(window.action(u"settings"_s), [](SettingsDialog* d) {
            auto* password = d->findChild<QLineEdit*>(u"proxyPassword"_s);
            QVERIFY(password->text().isEmpty());
            QVERIFY(!password->placeholderText().isEmpty());
            d->findChild<QRadioButton*>(u"proxySystem"_s)->click(); // switching mode keeps it too
        });
        QCOMPARE(network::proxy().mode, ProxySettings::Mode::System);
        QCOMPARE(secret(*m_secrets), u"pw"_s);

        // Clearing the user name forgets the password.
        runDialog(window.action(u"settings"_s),
                  [](SettingsDialog* d) { d->findChild<QLineEdit*>(u"proxyUser"_s)->clear(); });
        QVERIFY(secret(*m_secrets).isEmpty());
        QVERIFY(network::proxy().username.isEmpty());
    }
};

QTEST_MAIN(TestSettings)
#include "tst_settings.moc"
