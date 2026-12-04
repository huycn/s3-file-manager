#pragma once

#include "connections/NetworkSettings.h"
#include "transfer/TransferTypes.h"

#include <QDialog>

#include <optional>

class QCheckBox;
class QComboBox;
class QDialogButtonBox;
class QLabel;
class QLineEdit;
class QRadioButton;
class QTabWidget;
class QWidget;

namespace s3fm {

class TransferSettingsPage;

// Application settings (task 11.6): General (language, update check), Transfers (the engine's
// concurrency, multipart, bandwidth and retries) and Network (the proxy for every connection).
// Per-connection options (endpoint, timeouts, certificates) stay in the connection manager.
class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    enum class Page
    {
        General,
        Transfers,
        Network
    };

    // The proxy comes from network::proxy(); language and colours from QSettings.
    explicit SettingsDialog(const TransferSettings& transfers = {}, QWidget* parent = nullptr);

    void setCurrentPage(Page page);
    Page currentPage() const;

    // Chosen UI language code ("de", "zh_CN", ...); empty = follow the system.
    QString language() const;
    // Weekly update check (General page; only in builds with S3FM_UPDATE_CHECK).
    bool checkForUpdates() const;
    TransferSettings transferSettings() const;
    ProxySettings proxy() const;
    // The proxy password to store: a new one, or empty to remove it (the user name was
    // cleared). Nothing when it stays as it is.
    std::optional<QString> proxyPassword() const;

private:
    QWidget* createGeneralPage();
    QWidget* createNetworkPage();
    void updateProxy();

    QTabWidget* m_tabs;
    QDialogButtonBox* m_buttons = nullptr;
    QComboBox* m_language;
    QCheckBox* m_checkUpdates = nullptr;
    TransferSettingsPage* m_transfers;
    QRadioButton* m_proxySystem;
    QRadioButton* m_proxyNone;
    QRadioButton* m_proxyManual;
    QWidget* m_proxyDetails;
    QLineEdit* m_proxyUrl;
    QLineEdit* m_proxyUser;
    QLineEdit* m_proxyPassword;
    QLineEdit* m_proxyBypass;
    QLabel* m_proxyError;
    bool m_passwordEdited = false;
    bool m_hadUser = false;
};

} // namespace s3fm
