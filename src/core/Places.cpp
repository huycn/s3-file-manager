#include "core/Places.h"

#include <QSettings>

#include <utility>

namespace s3fm {

PlacesStore::PlacesStore(QObject* parent) : QObject(parent) {}

Location PlacesStore::normalized(const Location& location)
{
    return location.asDirectory();
}

QString PlacesStore::defaultName(const Location& location)
{
    const QString name = location.name();
    return name.isEmpty() ? location.displayString() : name;
}

void PlacesStore::setBookmarks(const QList<Bookmark>& bookmarks)
{
    QList<Bookmark> clean;
    for (Bookmark b : bookmarks) {
        if (!b.location.isValid())
            continue;
        b.location = normalized(b.location);
        b.name = b.name.trimmed();
        if (b.name.isEmpty())
            b.name = defaultName(b.location);
        clean.push_back(b);
    }
    if (clean == m_bookmarks)
        return;
    m_bookmarks = std::move(clean);
    Q_EMIT bookmarksChanged();
}

bool PlacesStore::addBookmark(const Bookmark& bookmark)
{
    if (!bookmark.location.isValid() || bookmarkIndex(bookmark.location) >= 0)
        return false;
    Bookmark b{bookmark.name.trimmed(), normalized(bookmark.location)};
    if (b.name.isEmpty())
        b.name = defaultName(b.location);
    m_bookmarks.push_back(b);
    Q_EMIT bookmarksChanged();
    return true;
}

void PlacesStore::removeBookmark(int index)
{
    if (index < 0 || index >= m_bookmarks.size())
        return;
    m_bookmarks.removeAt(index);
    Q_EMIT bookmarksChanged();
}

int PlacesStore::bookmarkIndex(const Location& location) const
{
    const Location wanted = normalized(location);
    for (qsizetype i = 0; i < m_bookmarks.size(); ++i) {
        if (m_bookmarks[i].location == wanted)
            return int(i);
    }
    return -1;
}

void PlacesStore::addRecent(const Location& location)
{
    if (!location.isValid())
        return;
    const Location l = normalized(location);
    if (!m_recent.isEmpty() && m_recent.first() == l)
        return;
    m_recent.removeAll(l);
    m_recent.prepend(l);
    while (m_recent.size() > MaxRecent)
        m_recent.removeLast();
    Q_EMIT recentChanged();
}

void PlacesStore::removeRecent(const Location& location)
{
    if (m_recent.removeAll(normalized(location)) > 0)
        Q_EMIT recentChanged();
}

void PlacesStore::clearRecent()
{
    if (m_recent.isEmpty())
        return;
    m_recent.clear();
    Q_EMIT recentChanged();
}

void PlacesStore::load(QSettings& settings)
{
    QList<Bookmark> bookmarks;
    const int n = settings.beginReadArray(QStringLiteral("bookmarks"));
    for (int i = 0; i < n; ++i) {
        settings.setArrayIndex(i);
        bookmarks.push_back(Bookmark{settings.value(QStringLiteral("name")).toString(),
                                     Location::fromString(settings.value(QStringLiteral("location")).toString())});
    }
    settings.endArray();
    setBookmarks(bookmarks);

    QList<Location> recent;
    const QStringList saved = settings.value(QStringLiteral("recentLocations")).toStringList();
    for (const QString& s : saved) {
        const Location l = Location::fromString(s);
        if (l.isValid() && !recent.contains(normalized(l)))
            recent.push_back(normalized(l));
        if (recent.size() == MaxRecent)
            break;
    }
    if (recent != m_recent) {
        m_recent = std::move(recent);
        Q_EMIT recentChanged();
    }
}

void PlacesStore::save(QSettings& settings) const
{
    settings.remove(QStringLiteral("bookmarks"));
    settings.beginWriteArray(QStringLiteral("bookmarks"), int(m_bookmarks.size()));
    for (qsizetype i = 0; i < m_bookmarks.size(); ++i) {
        settings.setArrayIndex(int(i));
        settings.setValue(QStringLiteral("name"), m_bookmarks[i].name);
        settings.setValue(QStringLiteral("location"), m_bookmarks[i].location.toString());
    }
    settings.endArray();
    QStringList recent;
    for (const Location& l : m_recent)
        recent.push_back(l.toString());
    settings.setValue(QStringLiteral("recentLocations"), recent);
}

} // namespace s3fm
