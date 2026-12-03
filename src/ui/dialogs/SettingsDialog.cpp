#include "ui/dialogs/SettingsDialog.h"

#include "ui/I18n.h"
#include "ui/Theme.h"
#include "ui/dialogs/TransferSettingsPage.h"

#include <QButtonGroup>
#include <QCollator>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QTabWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace s3fm {

SettingsDialog::SettingsDialog(const TransferSettings& transfers, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Settings"));
    setMinimumWidth(520);
    auto* layout = new QVBoxLayout(this);
    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName(QStringLiteral("pages"));
    m_tabs->addTab(createGeneralPage(), tr("&General"));
    m_transfers = new TransferSettingsPage(transfers, m_tabs);
    m_tabs->addTab(m_transfers, tr("&Transfers"));
    m_tabs->addTab(createNetworkPage(), tr("&Network"));
    layout->addWidget(m_tabs);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(m_buttons);
    updateProxy();
}

QWidget* SettingsDialog::createGeneralPage()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    auto* form = new QFormLayout;

    m_language = new QComboBox(page);
    m_language->setObjectName(QStringLiteral("language"));
    m_language->addItem(tr("System default (%1)").arg(nativeLanguageName(QLocale::system())), QString());
    // Each language under its own name, so everyone finds theirs; sorted alphabetically.
    QList<std::pair<QString, QString>> languages; // (name, code)
    const QStringList codes = availableLanguages();
    for (const QString& code : codes)
        languages.emplace_back(nativeLanguageName(QLocale(code)), code);
    QCollator collator;
    std::sort(languages.begin(), languages.end(),
              [&collator](const auto& a, const auto& b) { return collator.compare(a.first, b.first) < 0; });
    for (const auto& [name, code] : std::as_const(languages))
        m_language->addItem(name, code);
    const int current = m_language->findData(languageSetting());
    m_language->setCurrentIndex(current < 0 ? 0 : current);
    form->addRow(tr("&Language:"), m_language);

    m_colorScheme = new QComboBox(page);
    m_colorScheme->setObjectName(QStringLiteral("colorScheme"));
    m_colorScheme->addItem(tr("System default"), QStringLiteral("system"));
    m_colorScheme->addItem(tr("Light"), QStringLiteral("light"));
    m_colorScheme->addItem(tr("Dark"), QStringLiteral("dark"));
    const int scheme = m_colorScheme->findData(theme::colorSchemeSetting());
    m_colorScheme->setCurrentIndex(scheme < 0 ? 0 : scheme);
    form->addRow(tr("&Colors:"), m_colorScheme);
    layout->addLayout(form);

    auto* note =
        new QLabel(tr("<small>A new language is used after restarting S3 File Manager.</small>"), page);
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addStretch(1);
    return page;
}

QWidget* SettingsDialog::createNetworkPage()
{
    const ProxySettings proxy = network::proxy();
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    m_proxySystem = new QRadioButton(tr("Use the &system proxy settings"), page);
    m_proxyNone = new QRadioButton(tr("N&o proxy"), page);
    m_proxyManual = new QRadioButton(tr("&Manual proxy:"), page);
    m_proxySystem->setObjectName(QStringLiteral("proxySystem"));
    m_proxyNone->setObjectName(QStringLiteral("proxyNone"));
    m_proxyManual->setObjectName(QStringLiteral("proxyManual"));
    auto* group = new QButtonGroup(page);
    for (QRadioButton* b : {m_proxySystem, m_proxyNone, m_proxyManual}) {
        group->addButton(b);
        layout->addWidget(b);
#ifndef Q_OS_WIN
        if (b == m_proxySystem) {
            // With curl, the system proxy is the environment's (Windows asks the system).
            auto* hint = new QLabel(
                tr("<small>From the http_proxy, https_proxy and no_proxy environment variables.</small>"),
                page);
            hint->setWordWrap(true);
            hint->setContentsMargins(24, 0, 0, 0);
            layout->addWidget(hint);
        }
#endif
    }
    (proxy.mode == ProxySettings::Mode::None     ? m_proxyNone
     : proxy.mode == ProxySettings::Mode::Manual ? m_proxyManual
                                                 : m_proxySystem)
        ->setChecked(true);

    m_proxyDetails = new QWidget(page);
    auto* form = new QFormLayout(m_proxyDetails);
    form->setContentsMargins(24, 0, 0, 0);
    m_proxyUrl = new QLineEdit(proxy.url, m_proxyDetails);
    m_proxyUrl->setObjectName(QStringLiteral("proxyUrl"));
    m_proxyUrl->setPlaceholderText(QStringLiteral("http://proxy.example.com:3128"));
    form->addRow(tr("&Address:"), m_proxyUrl);
    m_proxyUser = new QLineEdit(proxy.username, m_proxyDetails);
    m_proxyUser->setObjectName(QStringLiteral("proxyUser"));
    m_proxyUser->setPlaceholderText(tr("No authentication"));
    form->addRow(tr("&User name:"), m_proxyUser);
    m_proxyPassword = new QLineEdit(m_proxyDetails);
    m_proxyPassword->setObjectName(QStringLiteral("proxyPassword"));
    m_proxyPassword->setEchoMode(QLineEdit::Password);
    m_hadUser = !proxy.username.trimmed().isEmpty();
    // Only look into the keychain when a password can be stored (it may ask to unlock).
    if (m_hadUser && network::hasProxyPassword())
        m_proxyPassword->setPlaceholderText(tr("Stored in the system keychain"));
    form->addRow(tr("&Password:"), m_proxyPassword);
    m_proxyBypass = new QLineEdit(proxy.bypass.join(QStringLiteral(", ")), m_proxyDetails);
    m_proxyBypass->setObjectName(QStringLiteral("proxyBypass"));
    m_proxyBypass->setPlaceholderText(QStringLiteral("localhost, .internal.example.com"));
    form->addRow(tr("&Bypass for:"), m_proxyBypass);
    layout->addWidget(m_proxyDetails);

    m_proxyError = new QLabel(page);
    m_proxyError->setObjectName(QStringLiteral("proxyError"));
    m_proxyError->setWordWrap(true);
    theme::useErrorText(m_proxyError);
    layout->addWidget(m_proxyError);

    auto* note = new QLabel(tr("<small>The proxy is used by every connection, from its next request on. "
                               "Endpoints, timeouts and certificate checks are set per connection in "
                               "Connections &gt; Manage Connections.</small>"),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addStretch(1);

    connect(group, &QButtonGroup::buttonToggled, this, &SettingsDialog::updateProxy);
    for (QLineEdit* e : {m_proxyUrl, m_proxyUser, m_proxyBypass})
        connect(e, &QLineEdit::textChanged, this, &SettingsDialog::updateProxy);
    connect(m_proxyPassword, &QLineEdit::textEdited, this, [this] { m_passwordEdited = true; });
    return page;
}

void SettingsDialog::updateProxy()
{
    if (!m_buttons)
        return;
    const bool manual = m_proxyManual->isChecked();
    m_proxyDetails->setEnabled(manual);
    m_proxyPassword->setEnabled(manual && !m_proxyUser->text().trimmed().isEmpty());
    const QString error = proxy().validate();
    m_proxyError->setText(error);
    m_proxyError->setVisible(!error.isEmpty());
    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(error.isEmpty());
}

void SettingsDialog::setCurrentPage(Page page)
{
    m_tabs->setCurrentIndex(static_cast<int>(page));
}

SettingsDialog::Page SettingsDialog::currentPage() const
{
    return static_cast<Page>(m_tabs->currentIndex());
}

QString SettingsDialog::language() const
{
    return m_language->currentData().toString();
}

QString SettingsDialog::colorScheme() const
{
    return m_colorScheme->currentData().toString();
}

TransferSettings SettingsDialog::transferSettings() const
{
    return m_transfers->settings();
}

ProxySettings SettingsDialog::proxy() const
{
    ProxySettings p = network::proxy(); // unchanged fields keep their values
    p.mode = m_proxyManual->isChecked() ? ProxySettings::Mode::Manual
             : m_proxyNone->isChecked() ? ProxySettings::Mode::None
                                        : ProxySettings::Mode::System;
    p.url = m_proxyUrl->text().trimmed();
    p.username = m_proxyUser->text().trimmed();
    p.bypass = ProxySettings::splitHosts(m_proxyBypass->text());
    return p;
}

std::optional<QString> SettingsDialog::proxyPassword() const
{
    // Kept while only the mode changes; forgotten with the user name.
    if (m_proxyUser->text().trimmed().isEmpty())
        return m_hadUser ? std::optional<QString>(QString()) : std::nullopt;
    if (m_passwordEdited)
        return m_proxyPassword->text();
    return std::nullopt;
}

} // namespace s3fm
