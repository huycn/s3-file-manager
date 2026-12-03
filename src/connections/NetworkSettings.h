#pragma once

#include "core/Error.h"

#include <QString>
#include <QStringList>

#include <memory>

class QSettings;

namespace s3fm {

class SecretStore;

// Proxy for every S3 connection (task 11.6). The password is not part of QSettings: it lives
// in the secret store under kProxySecretKey.
struct ProxySettings
{
    enum class Mode
    {
        System, // the platform's proxy (environment variables with curl, the system setting on Windows)
        None,   // always connect directly
        Manual
    };

    Mode mode = Mode::System;
    QString url;        // Manual: "http://host:port" or "https://host:port"; "host:port" means http
    QString username;   // Manual: empty = no authentication
    QStringList bypass; // Manual: hosts reached directly ("localhost", ".example.com")

    static constexpr const char* kSecretKey = "network:proxy";

    // Empty when valid; otherwise a message for the settings dialog.
    QString validate() const;
    // Scheme, host and port of `url`; false if it does not parse.
    bool parse(QString* scheme, QString* host, int* port) const;
    // Splits "a, b; c d" into host names.
    static QStringList splitHosts(const QString& text);
    // True if `host` is reached directly: a bypass entry equals it or is a domain it is in
    // ("example.com", ".example.com" and "*.example.com" all cover "s3.example.com"); "*" covers
    // every host. Case-insensitive.
    bool bypasses(const QString& host) const;

    void load(QSettings& settings);
    void save(QSettings& settings) const;

    bool operator==(const ProxySettings&) const = default;
};

// The proxy every S3 client created from now on uses. Thread-safe.
namespace network {

ProxySettings proxy();
// Replaces the proxy. Existing sessions rebuild their clients before their next request.
void setProxy(const ProxySettings& proxy);
// Changes with every setProxy() or password change; sessions compare it to drop old clients.
quint64 proxyGeneration();

// Where the proxy password is kept (the OS keychain in the program; tests use memory).
void setSecretStore(std::shared_ptr<SecretStore> store);
// The password for a Manual proxy with a user name: read once from the secret store, then
// cached. Empty without a user name or when none is stored.
Result<QString> proxyPassword();
// Stores the password (empty: removes it) and makes clients pick it up.
VoidResult setProxyPassword(const QString& password);
// True if a password is stored (does not cache it).
bool hasProxyPassword();

} // namespace network

} // namespace s3fm
