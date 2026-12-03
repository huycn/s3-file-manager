#include "connections/NetworkSettings.h"

#include "connections/SecretStore.h"

#include <QCoreApplication>
#include <QMutex>
#include <QRegularExpression>
#include <QSettings>
#include <QUrl>

#include <atomic>
#include <optional>

namespace s3fm {

namespace {

struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::ProxySettings)
};

QString modeName(ProxySettings::Mode mode)
{
    switch (mode) {
    case ProxySettings::Mode::None:
        return QStringLiteral("none");
    case ProxySettings::Mode::Manual:
        return QStringLiteral("manual");
    case ProxySettings::Mode::System:
        break;
    }
    return QStringLiteral("system");
}

struct State
{
    QMutex mutex;
    ProxySettings proxy;
    std::shared_ptr<SecretStore> store;
    std::optional<QString> password; // cached after the first read
    std::atomic<quint64> generation{1};
};

State& state()
{
    static State s;
    return s;
}

} // namespace

bool ProxySettings::parse(QString* scheme, QString* host, int* port) const
{
    QString text = url.trimmed();
    if (text.isEmpty())
        return false;
    if (!text.contains(QStringLiteral("://")))
        text.prepend(QStringLiteral("http://"));
    const QUrl u(text, QUrl::StrictMode);
    if (!u.isValid() || u.host().isEmpty() || (u.scheme() != u"http" && u.scheme() != u"https"))
        return false;
    if (!u.userInfo().isEmpty() || (!u.path().isEmpty() && u.path() != u"/") || u.hasQuery() ||
        u.hasFragment())
        return false;
    if (scheme)
        *scheme = u.scheme();
    if (host)
        *host = u.host();
    if (port)
        *port = u.port(u.scheme() == u"https" ? 443 : 80);
    return true;
}

QString ProxySettings::validate() const
{
    if (mode != Mode::Manual)
        return {};
    if (url.trimmed().isEmpty())
        return Tr::tr("Enter the proxy address, for example http://proxy.example.com:3128.");
    if (url.contains(u'@'))
        return Tr::tr("Enter the user name in its own field: the address must not contain it.");
    if (!parse(nullptr, nullptr, nullptr))
        return Tr::tr("The proxy address must look like http://host:port or https://host:port.");
    return {};
}

QStringList ProxySettings::splitHosts(const QString& text)
{
    static const QRegularExpression separators(QStringLiteral("[,;\\s]+"));
    return text.split(separators, Qt::SkipEmptyParts);
}

bool ProxySettings::bypasses(const QString& host) const
{
    const QString h = host.toLower();
    for (QString entry : bypass) {
        entry = entry.trimmed().toLower();
        if (entry == u"*")
            return true;
        if (entry.startsWith(u"*."))
            entry.remove(0, 1);
        if (entry.startsWith(u'.'))
            entry.remove(0, 1);
        if (!entry.isEmpty() && (h == entry || h.endsWith(u'.' + entry)))
            return true;
    }
    return false;
}

void ProxySettings::load(QSettings& settings)
{
    settings.beginGroup(QStringLiteral("network"));
    const QString m = settings.value(QStringLiteral("proxyMode")).toString();
    mode = m == u"none" ? Mode::None : m == u"manual" ? Mode::Manual : Mode::System;
    url = settings.value(QStringLiteral("proxyUrl")).toString();
    username = settings.value(QStringLiteral("proxyUser")).toString();
    bypass = settings.value(QStringLiteral("proxyBypass")).toStringList();
    settings.endGroup();
}

void ProxySettings::save(QSettings& settings) const
{
    settings.beginGroup(QStringLiteral("network"));
    settings.setValue(QStringLiteral("proxyMode"), modeName(mode));
    settings.setValue(QStringLiteral("proxyUrl"), url.trimmed());
    settings.setValue(QStringLiteral("proxyUser"), username.trimmed());
    settings.setValue(QStringLiteral("proxyBypass"), bypass);
    settings.endGroup();
}

namespace network {

ProxySettings proxy()
{
    State& s = state();
    QMutexLocker lock(&s.mutex);
    return s.proxy;
}

void setProxy(const ProxySettings& proxy)
{
    State& s = state();
    QMutexLocker lock(&s.mutex);
    if (s.proxy == proxy)
        return;
    s.proxy = proxy;
    ++s.generation;
}

quint64 proxyGeneration()
{
    return state().generation.load();
}

void setSecretStore(std::shared_ptr<SecretStore> store)
{
    State& s = state();
    QMutexLocker lock(&s.mutex);
    s.store = std::move(store);
    s.password.reset();
    ++s.generation;
}

Result<QString> proxyPassword()
{
    State& s = state();
    std::shared_ptr<SecretStore> store;
    quint64 generation = 0;
    {
        QMutexLocker lock(&s.mutex);
        if (s.proxy.mode != ProxySettings::Mode::Manual || s.proxy.username.trimmed().isEmpty())
            return QString();
        if (s.password)
            return *s.password;
        if (!s.store)
            return QString();
        store = s.store;
        generation = s.generation.load();
    }
    // Blocks on the keychain like connection secrets do (outside the lock: the keychain may run
    // a local event loop). Only the first client waits; the result is cached.
    Result<QString> stored = store->read(QString::fromLatin1(ProxySettings::kSecretKey));
    if (!stored) {
        if (stored.error().code != ErrorCode::NotFound)
            return Error::make(ErrorCode::Authentication, Tr::tr("Could not read the proxy password"),
                               stored.error().message + u' ' + stored.error().detail);
        stored = QString();
    }
    QMutexLocker lock(&s.mutex);
    if (s.generation.load() == generation) // not replaced meanwhile
        s.password = stored.value();
    return s.password.value_or(stored.value());
}

VoidResult setProxyPassword(const QString& password)
{
    State& s = state();
    std::shared_ptr<SecretStore> store;
    {
        QMutexLocker lock(&s.mutex);
        store = s.store;
    }
    if (store) {
        const QString key = QString::fromLatin1(ProxySettings::kSecretKey);
        VoidResult written = password.isEmpty() ? store->remove(key) : store->write(key, password);
        if (!written && !(password.isEmpty() && written.error().code == ErrorCode::NotFound))
            return written.error();
    }
    QMutexLocker lock(&s.mutex);
    s.password = password;
    ++s.generation;
    return {};
}

bool hasProxyPassword()
{
    State& s = state();
    std::shared_ptr<SecretStore> store;
    {
        QMutexLocker lock(&s.mutex);
        if (s.password)
            return !s.password->isEmpty();
        store = s.store;
    }
    if (!store)
        return false;
    const Result<QString> stored = store->read(QString::fromLatin1(ProxySettings::kSecretKey));
    return stored && !stored.value().isEmpty();
}

} // namespace network

} // namespace s3fm
