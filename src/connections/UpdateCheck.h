#pragma once

#include "core/Error.h"

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QUrl>
#include <QVersionNumber>

#include <chrono>

class QNetworkAccessManager;
class QNetworkProxy;
class QNetworkProxyQuery;
class QNetworkReply;

namespace s3fm {

struct ProxySettings;

// Checks GitHub for a newer release: automatically once a week, or on request (Help > Check for
// Updates). It only tells the user; downloading and installing stays theirs. Builds that a
// package manager updates (AUR, Flatpak) are configured with -DS3FM_UPDATE_CHECK=OFF and never
// check, show no setting and no menu item.
namespace updates {

inline constexpr bool kAvailable = S3FM_UPDATE_CHECK != 0;
inline constexpr std::chrono::days kInterval{7};
// After a failed automatic check, the next try waits this long (not every start).
inline constexpr std::chrono::hours kRetryAfterFailure{24};

// The newest release, from latest.json: the release workflow attaches it to every GitHub release
// as {"version": "1.2.3", "page": "https://github.com/.../releases/tag/v1.2.3"}.
struct Release
{
    QVersionNumber version;
    QUrl page; // where to download it (https only; otherwise the releases page)
};

// .../releases/latest/download/latest.json: GitHub redirects it to the asset of the newest
// published release (drafts and pre-releases never count), served without the API's rate limit.
// S3FM_UPDATE_URL overrides it.
QUrl latestUrl();
QUrl releasesPage();
QVersionNumber currentVersion();
Result<Release> parseLatest(const QByteArray& json);

// QSettings group "updates": check (default true), lastCheck and lastAttempt (UTC).
bool enabled();
void setEnabled(bool on);
// Whether an automatic check is due at `now`: a week after the last successful check, and not
// within a day of a failed one.
bool due(const QDateTime& now);
void recordCheck(const QDateTime& now, bool succeeded);

// The proxy for the app's own HTTP requests, from the setting every S3 connection uses (D41).
// Manual: an HTTP proxy (Qt cannot speak TLS to the proxy itself); user name and password are
// supplied when the proxy asks for them.
QList<QNetworkProxy> proxiesFor(const ProxySettings& settings, const QNetworkProxyQuery& query);

} // namespace updates

class UpdateChecker : public QObject
{
    Q_OBJECT

public:
    explicit UpdateChecker(QObject* parent = nullptr);
    ~UpdateChecker() override;

    void setUrl(const QUrl& url) { m_url = url; }
    QUrl url() const { return m_url; }
    bool isRunning() const { return !m_reply.isNull(); }

    // Fetches latest.json; finishes with checked() or failed(). While one runs, another call
    // only marks it as requested by the user (the result is then shown even if it was automatic).
    void check(bool automatic = false);
    // check(true) if checks are enabled and one is due; records when it ran.
    void checkIfDue();

signals:
    // The newest published release; it can be the running version (or older, in a dev build).
    void checked(const s3fm::updates::Release& latest, bool automatic);
    void failed(const s3fm::Error& error, bool automatic);

private:
    void finish();

    QNetworkAccessManager* m_nam;
    QUrl m_url;
    QPointer<QNetworkReply> m_reply;
    bool m_automatic = false;
    bool m_proxyAuthTried = false;
};

} // namespace s3fm
