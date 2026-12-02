#pragma once

#include "core/Location.h"

#include <QList>
#include <QObject>
#include <QString>

class QSettings;

namespace s3fm {

struct Bookmark
{
    QString name;
    Location location;

    friend bool operator==(const Bookmark& a, const Bookmark& b)
    {
        return a.name == b.name && a.location == b.location;
    }
};

// Bookmarked folders and recently visited folders (task 10.5), shared by every panel and
// tab. Folders are compared as directories (s3://c/b/x and s3://c/b/x/ are one place).
// Nothing is persisted on its own: load()/save() read and write the "bookmarks" array and
// the "recentLocations" list of a QSettings; changed() asks the owner to save.
class PlacesStore : public QObject
{
    Q_OBJECT

public:
    static constexpr int MaxRecent = 20;

    explicit PlacesStore(QObject* parent = nullptr);

    const QList<Bookmark>& bookmarks() const { return m_bookmarks; }
    // Replaces every bookmark (Manage Bookmarks); entries with an invalid location are dropped,
    // empty names get defaultName().
    void setBookmarks(const QList<Bookmark>& bookmarks);
    // Appends a bookmark; false (and nothing changes) if the folder is bookmarked already.
    bool addBookmark(const Bookmark& bookmark);
    void removeBookmark(int index);
    // Index of the bookmark for `location`, or -1.
    int bookmarkIndex(const Location& location) const;

    // Most recent first, at most MaxRecent.
    const QList<Location>& recent() const { return m_recent; }
    // Moves `location` to the front (or adds it there).
    void addRecent(const Location& location);
    void removeRecent(const Location& location);
    void clearRecent();

    void load(QSettings& settings);
    void save(QSettings& settings) const;

    // Name proposed for a bookmark of `location`: the folder, bucket or connection name, or
    // the address for roots.
    static QString defaultName(const Location& location);

Q_SIGNALS:
    void bookmarksChanged();
    void recentChanged();

private:
    static Location normalized(const Location& location);

    QList<Bookmark> m_bookmarks;
    QList<Location> m_recent;
};

} // namespace s3fm
