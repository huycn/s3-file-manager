#include "core/Places.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace s3fm;
using namespace Qt::StringLiterals;

class TestPlaces : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void defaultNames()
    {
        QCOMPARE(PlacesStore::defaultName(Location::local(QStringLiteral("/home/me/docs"))), u"docs"_s);
        QCOMPARE(PlacesStore::defaultName(Location::s3(QStringLiteral("aws"), QStringLiteral("bucket"))),
                 u"bucket"_s);
        QCOMPARE(PlacesStore::defaultName(Location::s3(QStringLiteral("aws"), QStringLiteral("b"), u"a/b/"_s)),
                 u"b"_s);
        QCOMPARE(PlacesStore::defaultName(Location::s3(QStringLiteral("aws"))), u"aws"_s);
        QCOMPARE(PlacesStore::defaultName(Location::s3Root()), Location::s3Root().displayString());
#ifndef Q_OS_WIN
        QCOMPARE(PlacesStore::defaultName(Location::localRoot()), u"/"_s);
#endif
    }

    void bookmarksAreUniqueFolders()
    {
        PlacesStore store;
        QSignalSpy changed(&store, &PlacesStore::bookmarksChanged);
        const Location prefix = Location::s3(QStringLiteral("aws"), QStringLiteral("b"), u"logs"_s);
        QVERIFY(store.addBookmark(Bookmark{u"  Logs  "_s, prefix}));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(store.bookmarks().first().name, u"Logs"_s);
        QCOMPARE(store.bookmarks().first().location, prefix.asDirectory());
        // Same folder, written as a directory: refused.
        QVERIFY(!store.addBookmark(Bookmark{u"again"_s, prefix.asDirectory()}));
        QVERIFY(!store.addBookmark(Bookmark{u"invalid"_s, Location()}));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(store.bookmarkIndex(prefix), 0);
        QCOMPARE(store.bookmarkIndex(Location::s3(QStringLiteral("aws"), QStringLiteral("b"))), -1);

        QVERIFY(store.addBookmark(Bookmark{QString(), Location::local(QStringLiteral("/tmp"))}));
        QCOMPARE(store.bookmarks().last().name, u"tmp"_s); // empty name: default
        store.removeBookmark(0);
        QCOMPARE(store.bookmarks().size(), 1);
        store.removeBookmark(5); // ignored
        QCOMPARE(changed.size(), 3);
    }

    void setBookmarksCleansUp()
    {
        PlacesStore store;
        QSignalSpy changed(&store, &PlacesStore::bookmarksChanged);
        const QList<Bookmark> list = {
            Bookmark{u"A"_s, Location::local(QStringLiteral("/a"))},
            Bookmark{u"broken"_s, Location()},
            Bookmark{u" "_s, Location::s3(QStringLiteral("c"), QStringLiteral("b"), u"k"_s)},
        };
        store.setBookmarks(list);
        QCOMPARE(changed.size(), 1);
        QCOMPARE(store.bookmarks().size(), 2);
        QCOMPARE(store.bookmarks()[1].name, u"k"_s);
        QCOMPARE(store.bookmarks()[1].location.key(), u"k/"_s);
        store.setBookmarks(store.bookmarks()); // unchanged: no signal
        QCOMPARE(changed.size(), 1);
    }

    void recentIsMostRecentFirst()
    {
        PlacesStore store;
        QSignalSpy changed(&store, &PlacesStore::recentChanged);
        const Location a = Location::local(QStringLiteral("/a"));
        const Location b = Location::s3(QStringLiteral("c"), QStringLiteral("b"), u"x"_s);
        store.addRecent(a);
        store.addRecent(b);
        store.addRecent(b.asDirectory()); // already first: nothing changes
        QCOMPARE(changed.size(), 2);
        store.addRecent(a);
        QCOMPARE(store.recent(), (QList<Location>{a, b.asDirectory()}));
        store.addRecent(Location());
        QCOMPARE(store.recent().size(), 2);
        for (int i = 0; i < PlacesStore::MaxRecent + 5; ++i)
            store.addRecent(Location::local(QStringLiteral("/dir%1").arg(i)));
        QCOMPARE(store.recent().size(), PlacesStore::MaxRecent);
        QCOMPARE(store.recent().first(),
                 Location::local(QStringLiteral("/dir%1").arg(PlacesStore::MaxRecent + 4)));
        store.removeRecent(store.recent().first());
        QCOMPARE(store.recent().size(), PlacesStore::MaxRecent - 1);
        store.clearRecent();
        QVERIFY(store.recent().isEmpty());
    }

    void persists()
    {
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("places.ini"));
        PlacesStore store;
        store.addBookmark(Bookmark{u"Home & work"_s, Location::local(QStringLiteral("/home/me"))});
        store.addBookmark(Bookmark{u"Logs"_s, Location::s3(QStringLiteral("my-aws"), QStringLiteral("bkt"),
                                                            u"a b/%#?/"_s)});
        store.addRecent(Location::s3(QStringLiteral("my-aws")));
        store.addRecent(Location::local(QStringLiteral("/tmp")));
        {
            QSettings settings(file, QSettings::IniFormat);
            settings.beginGroup(QStringLiteral("places"));
            store.save(settings);
        }
        PlacesStore loaded;
        {
            QSettings settings(file, QSettings::IniFormat);
            settings.beginGroup(QStringLiteral("places"));
            loaded.load(settings);
        }
        QCOMPARE(loaded.bookmarks(), store.bookmarks());
        QCOMPARE(loaded.recent(), store.recent());

        // Fewer bookmarks saved later: no stale array entries.
        store.removeBookmark(0);
        {
            QSettings settings(file, QSettings::IniFormat);
            settings.beginGroup(QStringLiteral("places"));
            store.save(settings);
        }
        {
            QSettings settings(file, QSettings::IniFormat);
            settings.beginGroup(QStringLiteral("places"));
            loaded.load(settings);
        }
        QCOMPARE(loaded.bookmarks(), store.bookmarks());
    }
};

QTEST_GUILESS_MAIN(TestPlaces)
#include "tst_places.moc"
