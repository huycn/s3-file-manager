#include "connections/UpdateCheck.h"

#include "connections/NetworkSettings.h"
#include "core/Logging.h"

#include <QAuthenticator>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkProxy>
#include <QNetworkProxyFactory>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>

namespace s3fm {

namespace {

struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::UpdateChecker)
};

constexpr auto kDefaultUrl = "https://github.com/huycn/s3-file-manager/releases/latest/download/latest.json";
constexpr auto kReleasesPage = "https://github.com/huycn/s3-file-manager/releases/latest";
constexpr qint64 kMaxSize = 64 * 1024; // latest.json is a few hundred bytes
constexpr int kTimeoutMs = 30'000;

QString key(const char* name)
{
    return QStringLiteral("updates/") + QLatin1StringView(name);
}

// Every request of the checker asks the current proxy setting, so a change applies at once.
class ProxyFactory final : public QNetworkProxyFactory
{
public:
    QList<QNetworkProxy> queryProxy(const QNetworkProxyQuery& query) override
    {
        return updates::proxiesFor(network::proxy(), query);
    }
};

} // namespace

namespace updates {

QUrl latestUrl()
{
    const QString overridden = qEnvironmentVariable("S3FM_UPDATE_URL");
    return QUrl(overridden.isEmpty() ? QString::fromLatin1(kDefaultUrl) : overridden);
}

QUrl releasesPage()
{
    return QUrl(QString::fromLatin1(kReleasesPage));
}

QVersionNumber currentVersion()
{
    return QVersionNumber::fromString(QStringLiteral(S3FM_VERSION));
}

Result<Release> parseLatest(const QByteArray& json)
{
    const auto invalid = [] {
        return Error::make(ErrorCode::InvalidArgument, Tr::tr("The update information from GitHub is not valid."));
    };
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
        return invalid();
    const QJsonObject o = doc.object();
    QString text = o.value(QStringLiteral("version")).toString().trimmed();
    if (text.startsWith(u'v'))
        text.remove(0, 1);
    qsizetype end = 0;
    Release release;
    release.version = QVersionNumber::fromString(text, &end);
    if (release.version.isNull() || end != text.size())
        return invalid();
    // Opened in the browser: only an https page, never another scheme from the file.
    const QUrl page(o.value(QStringLiteral("page")).toString());
    release.page = page.isValid() && page.scheme() == u"https" && !page.host().isEmpty() ? page : releasesPage();
    return release;
}

bool enabled()
{
    return QSettings().value(key("check"), true).toBool();
}

void setEnabled(bool on)
{
    QSettings().setValue(key("check"), on);
}

bool due(const QDateTime& now)
{
    QSettings settings;
    // A time after `now` (the clock was wrong or went back) does not hold a check back.
    const auto within = [&now](const QDateTime& t, auto span) {
        return t.isValid() && t <= now && t.toSecsSinceEpoch() + std::chrono::seconds(span).count() > now.toSecsSinceEpoch();
    };
    if (within(settings.value(key("lastCheck")).toDateTime(), kInterval))
        return false;
    return !within(settings.value(key("lastAttempt")).toDateTime(), kRetryAfterFailure);
}

void recordCheck(const QDateTime& now, bool succeeded)
{
    QSettings settings;
    settings.setValue(key("lastAttempt"), now.toUTC());
    if (succeeded)
        settings.setValue(key("lastCheck"), now.toUTC());
}

QList<QNetworkProxy> proxiesFor(const ProxySettings& settings, const QNetworkProxyQuery& query)
{
    switch (settings.mode) {
    case ProxySettings::Mode::System:
        return QNetworkProxyFactory::systemProxyForQuery(query);
    case ProxySettings::Mode::None:
        return {QNetworkProxy(QNetworkProxy::NoProxy)};
    case ProxySettings::Mode::Manual:
        break;
    }
    QString scheme, host;
    int port = 0;
    if (settings.bypasses(query.peerHostName()) || !settings.parse(&scheme, &host, &port))
        return {QNetworkProxy(QNetworkProxy::NoProxy)};
    // No user name here: Qt would first try it with an empty password. Both are given together
    // when the proxy asks (proxyAuthenticationRequired).
    return {QNetworkProxy(QNetworkProxy::HttpProxy, host, static_cast<quint16>(port))};
}

} // namespace updates

UpdateChecker::UpdateChecker(QObject* parent)
    : QObject(parent), m_nam(new QNetworkAccessManager(this)), m_url(updates::latestUrl())
{
    m_nam->setProxyFactory(new ProxyFactory); // takes ownership
    connect(m_nam, &QNetworkAccessManager::proxyAuthenticationRequired, this,
            [this](const QNetworkProxy&, QAuthenticator* auth) {
                // Once per check: if the stored password is refused, the check fails instead of
                // asking again (there is nobody to ask during an automatic check).
                const ProxySettings proxy = network::proxy();
                if (m_proxyAuthTried || proxy.username.isEmpty())
                    return;
                m_proxyAuthTried = true;
                const Result<QString> password = network::proxyPassword();
                auth->setUser(proxy.username);
                if (password)
                    auth->setPassword(password.value());
            });
}

UpdateChecker::~UpdateChecker()
{
    if (QNetworkReply* reply = m_reply.data())
        reply->abort();
}

void UpdateChecker::check(bool automatic)
{
    if (m_reply) {
        m_automatic = m_automatic && automatic;
        return;
    }
    m_automatic = automatic;
    m_proxyAuthTried = false;
    // Without cached proxy credentials or connections: a proxy password changed since the
    // last check is used, not the old one.
    m_nam->clearAccessCache();
    QNetworkRequest request(m_url);
    request.setTransferTimeout(kTimeoutMs);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("S3FileManager/" S3FM_VERSION));
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    // GitHub answers with a redirect to its download host; never follow one to plain http.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    m_reply = m_nam->get(request);
    connect(m_reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64) {
        QNetworkReply* reply = m_reply.data();
        if (received > kMaxSize && reply)
            reply->abort();
    });
    connect(m_reply, &QNetworkReply::finished, this, &UpdateChecker::finish);
}

void UpdateChecker::checkIfDue()
{
    if (!updates::kAvailable || !updates::enabled() || isRunning() || !updates::due(QDateTime::currentDateTimeUtc()))
        return;
    check(true);
}

void UpdateChecker::finish()
{
    QNetworkReply* reply = m_reply;
    if (!reply)
        return;
    reply->deleteLater();
    m_reply.clear();
    const bool automatic = m_automatic;
    const QByteArray body = reply->read(kMaxSize + 1);
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

    Result<updates::Release> result = [&]() -> Result<updates::Release> {
        if (reply->error() == QNetworkReply::OperationCanceledError || reply->error() == QNetworkReply::TimeoutError)
            return Error::make(ErrorCode::Timeout, Tr::tr("GitHub did not answer in time."), reply->errorString());
        if (status == 404)
            return Error::make(ErrorCode::NotFound, Tr::tr("No release was found on GitHub."), m_url.toString());
        if (reply->error() != QNetworkReply::NoError)
            return Error::make(ErrorCode::Network, Tr::tr("Could not reach GitHub."), reply->errorString());
        if (body.size() > kMaxSize)
            return Error::make(ErrorCode::InvalidArgument, Tr::tr("The update information from GitHub is not valid."));
        return updates::parseLatest(body);
    }();
    if (automatic)
        updates::recordCheck(QDateTime::currentDateTimeUtc(), result.ok());

    if (!result) {
        qCInfo(lcConnections).noquote() << "Update check failed:" << result.error().message << result.error().detail;
        emit failed(result.error(), automatic);
        return;
    }
    qCInfo(lcConnections).noquote() << "Update check: latest release" << result.value().version.toString()
                                     << "running" << updates::currentVersion().toString();
    emit checked(result.value(), automatic);
}

} // namespace s3fm
