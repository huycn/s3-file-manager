#include "app/CommandLine.h"
#include "connections/ConnectionStore.h"
#include "connections/NetworkSettings.h"
#include "connections/SecretStore.h"
#include "core/Async.h"
#include "core/LogBuffer.h"
#include "core/PrivateFiles.h"
#include "core/ProviderRegistry.h"
#include "providers/local/LocalProvider.h"
#include "providers/s3/AwsSdk.h"
#include "providers/s3/S3Provider.h"
#include "providers/s3/S3RootProvider.h"
#include "providers/s3/S3Session.h"
#include "transfer/TransferQueue.h"
#include "transfer/TransferStore.h"
#include "ui/I18n.h"
#include "ui/Theme.h"
#include "ui/mainwindow/MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QMessageBox>
#include <QSettings>
#include <QStandardPaths>
#include <QThreadPool>
#include <QTimer>

#include <cstdio>

namespace {

// stdout/stderr, and a message box on Windows (a GUI program has no console there).
void report(const QString& text, bool error)
{
    std::fputs(qPrintable(text + u'\n'), error ? stderr : stdout);
#ifdef Q_OS_WIN
    if (error)
        QMessageBox::critical(nullptr, QApplication::applicationName(), text);
    else
        QMessageBox::information(nullptr, QApplication::applicationName(), text);
#endif
}

} // namespace

int main(int argc, char* argv[])
{
    // Must outlive every S3 client; declared first so it is destroyed last.
    s3fm::AwsSdkGuard awsSdk;

    QApplication app(argc, argv);
    // Keeps recent log messages for View > Log; stderr still gets them all.
    s3fm::LogBuffer log;
    log.install();
    QApplication::setOrganizationName(QStringLiteral("s3fm"));
    QApplication::setApplicationName(QStringLiteral("S3 File Manager"));
    QApplication::setApplicationVersion(QStringLiteral(S3FM_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("io.github.huycn.s3fm"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    s3fm::installTranslations(app, s3fm::uiLocale()); // before any widget or string is created
    s3fm::theme::followSystemColorScheme();

    const s3fm::CommandLine commandLine = s3fm::parseCommandLine(QApplication::arguments());
    if (commandLine.outcome != s3fm::CommandLine::Outcome::Run) {
        const bool error = commandLine.outcome == s3fm::CommandLine::Outcome::Error;
        report(commandLine.message.trimmed(), error);
        return error ? 2 : 0;
    }

    // Temporary folders of instances that crashed. Copies opened for editing are kept for a
    // week, in case they hold changes that were never uploaded.
    s3fm::removeStaleTempDirs(QDir::tempPath(), s3fm::kEditTempPrefix, std::chrono::days(7));
    s3fm::removeStaleTempDirs(QDir::tempPath(), s3fm::kDragTempPrefix, {});
    s3fm::removeStaleTempDirs(QDir::tempPath(), s3fm::kStagingTempPrefix, {});

    s3fm::ProviderRegistry registry;
    registry.setLocalProvider(std::make_shared<s3fm::LocalProvider>());

    const auto keychain = std::make_shared<s3fm::KeychainSecretStore>();
    s3fm::ConnectionStore connections(keychain);
    connections.load();
    // Proxy for all connections (task 11.6); its password is read on first use.
    s3fm::network::setSecretStore(keychain);
    {
        QSettings settings;
        s3fm::ProxySettings proxy;
        proxy.load(settings);
        s3fm::network::setProxy(proxy);
    }
    QObject::connect(&connections, &s3fm::ConnectionStore::profileInvalidated, &app,
                     [&registry](const QString& id) { registry.invalidateConnection(id); });
    // Locations given on the command line (task 10.9).
    s3fm::Location startLeft;
    s3fm::Location startRight;
    for (const auto& [argument, target] :
         {std::pair{commandLine.left, &startLeft}, std::pair{commandLine.right, &startRight}}) {
        if (argument.isEmpty())
            continue;
        const auto resolved =
            s3fm::resolveStartupLocation(argument, commandLine.connection, connections.profiles(), QDir::currentPath());
        if (!resolved) {
            report(resolved.error().message, true);
            return 2;
        }
        *target = resolved.value();
    }
    registry.setS3RootProvider(std::make_shared<s3fm::S3RootProvider>(&connections));
    registry.setS3Factory([&connections](const QString& id) -> std::shared_ptr<s3fm::Provider> {
        auto profile = connections.profile(id);
        if (!profile)
            return nullptr;
        auto session = std::make_shared<s3fm::S3Session>(
            *profile, [&connections, id] { return connections.secret(id); });
        session->setSseKeyFetcher(
            [&connections, id](const QString& bucket) { return connections.sseCustomerKey(id, bucket); });
        return std::make_shared<s3fm::S3Provider>(session);
    });

    // Transfer queue; unfinished jobs are kept below the app data dir and resumed.
    s3fm::TransferQueue transfers(&registry);
    {
        QSettings settings;
        s3fm::TransferSettings ts;
        ts.load(settings);
        transfers.setSettings(ts);
    }
    transfers.setStore(std::make_shared<s3fm::TransferStore>(
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/transfers")));

    int rc = 0;
    {
        s3fm::MainWindow window(&registry, &connections, &transfers);
        window.show();
        window.startUpdateChecks();
        window.openStartupLocations(startLeft, startRight, commandLine.newTab);
        window.restoreTransfers();
        // Developer aid: S3FM_SCREENSHOT=<file.png> saves a screenshot after startup and quits.
        const QString screenshot = qEnvironmentVariable("S3FM_SCREENSHOT");
        if (!screenshot.isEmpty()) {
            // S3FM_SCREENSHOT_DIALOG=<action id> (e.g. connections, settings) triggers that action
            // and captures the dialog it opens instead of the main window.
            QAction* dialog = window.action(qEnvironmentVariable("S3FM_SCREENSHOT_DIALOG"));
            QTimer::singleShot(1500, &window, [&window, screenshot, dialog] {
                if (!dialog) {
                    window.grab().save(screenshot);
                    QApplication::quit();
                    return;
                }
                QTimer::singleShot(800, &window, [screenshot] {
                    if (QWidget* modal = QApplication::activeModalWidget())
                        modal->grab().save(screenshot);
                    QApplication::exit();
                });
                dialog->trigger();
            });
        }
        rc = QApplication::exec();
    }

    // Drain background work before providers and the AWS SDK go away.
    transfers.shutdown();
    s3fm::transferThreadPool()->waitForDone();
    s3fm::shutdownIoThreadPool();
    registry.clear();
    return rc;
}
