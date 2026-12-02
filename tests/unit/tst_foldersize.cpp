// Folder sizes on demand (task 10.6): calculateFolderSize() over the local provider (tree
// walk, hidden files, symlinks not followed) and an S3-like provider (flat prefix walk).

#include "common/MemoryProvider.h"
#include "core/FolderSize.h"
#include "core/OperationContext.h"
#include "providers/local/LocalProvider.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace s3fm;
using test::MemoryProvider;

namespace {

class FlatMemoryProvider : public MemoryProvider
{
public:
    using MemoryProvider::MemoryProvider;
    Capabilities capabilities(const Location& l) const override
    {
        return MemoryProvider::capabilities(l) | Capability::ImplicitDirectories;
    }
};

void writeFile(const QString& path, qint64 size)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(QByteArray(size, 'x'));
}

Result<FolderSize> sizeOf(Provider& provider, const Location& dir)
{
    OperationContext ctx;
    return calculateFolderSize(provider, dir, ctx);
}

} // namespace

class TestFolderSize : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void local()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString root = tmp.path() + QStringLiteral("/data");
        writeFile(root + QStringLiteral("/a.bin"), 100);
        writeFile(root + QStringLiteral("/sub/b.bin"), 2000);
        writeFile(root + QStringLiteral("/sub/deeper/c.bin"), 30000);
        writeFile(root + QStringLiteral("/.hidden/d.bin"), 5);
        writeFile(root + QStringLiteral("/sub/.e"), 7);
        QVERIFY(QDir().mkpath(root + QStringLiteral("/empty")));
#ifndef Q_OS_WIN
        // A folder symlink to somewhere big is not followed (it could loop or leave the tree).
        // (On Windows QFile::link makes a .lnk shortcut file, not a symlink.)
        writeFile(tmp.path() + QStringLiteral("/elsewhere/huge.bin"), 1024LL * 1024);
        QVERIFY(QFile::link(tmp.path() + QStringLiteral("/elsewhere"), root + QStringLiteral("/link")));
        const int linkFolders = 1;
#else
        const int linkFolders = 0;
#endif

        LocalProvider provider;
        auto r = sizeOf(provider, Location::local(root));
        QVERIFY2(r, qPrintable(r ? QString() : r.error().toString()));
        QCOMPARE(r->bytes, 100 + 2000 + 30000 + 5 + 7);
        QCOMPARE(r->files, 5);
        // sub, sub/deeper, .hidden, empty, link (counted, not entered)
        QCOMPARE(r->folders, 4 + linkFolders);

        auto empty = sizeOf(provider, Location::local(root + QStringLiteral("/empty")));
        QVERIFY(empty);
        QCOMPARE(*empty, FolderSize{});

        // A folder that does not exist (any more) has nothing in it.
        auto missing = sizeOf(provider, Location::local(root + QStringLiteral("/gone")));
        QVERIFY(missing);
        QCOMPARE(*missing, FolderSize{});
    }

    void flat()
    {
        FlatMemoryProvider provider(QStringLiteral("m"));
        provider.pageSize = 3;
        provider.addBucket(QStringLiteral("b"));
        provider.put(QStringLiteral("b"), QStringLiteral("top.txt"), QByteArray(4, 'x'));
        provider.put(QStringLiteral("b"), QStringLiteral("logs/"), {}); // folder marker
        provider.put(QStringLiteral("b"), QStringLiteral("logs/a.log"), QByteArray(10, 'x'));
        provider.put(QStringLiteral("b"), QStringLiteral("logs/2024/b.log"), QByteArray(20, 'x'));
        provider.put(QStringLiteral("b"), QStringLiteral("logs/2024/01/c.log"), QByteArray(30, 'x'));
        provider.put(QStringLiteral("b"), QStringLiteral("logs/empty/"), {});
        provider.put(QStringLiteral("b"), QStringLiteral("logsx/d.log"), QByteArray(99, 'x'));

        auto logs = sizeOf(provider, provider.loc(QStringLiteral("b"), QStringLiteral("logs/")));
        QVERIFY(logs);
        QCOMPARE(logs->bytes, 60);
        QCOMPARE(logs->files, 3);
        QCOMPARE(logs->folders, 3); // 2024, 2024/01, empty (markers are not files)

        auto bucket = sizeOf(provider, provider.loc(QStringLiteral("b")));
        QVERIFY(bucket);
        QCOMPARE(bucket->bytes, 4 + 60 + 99);
        QCOMPARE(bucket->files, 5);
        QCOMPARE(bucket->folders, 5); // logs, logs/2024, logs/2024/01, logs/empty, logsx
    }

    void progressAndCancel()
    {
        MemoryProvider provider(QStringLiteral("m"));
        provider.pageSize = 7;
        provider.addBucket(QStringLiteral("b"));
        for (int i = 0; i < 50; ++i)
            provider.put(QStringLiteral("b"), QStringLiteral("d%1/f%2").arg(i % 5).arg(i), "xy");
        const Location root = provider.loc(QStringLiteral("b"));

        QList<FolderSize> reports;
        OperationContext ctx;
        auto r = calculateFolderSize(
            provider, root, ctx, [&](const FolderSize& s) { reports.push_back(s); }, 10);
        QVERIFY(r);
        QCOMPARE(r->bytes, 100);
        QCOMPARE(r->files, 50);
        QCOMPARE(r->folders, 5);
        QCOMPARE(reports.size(), 5); // every 10 of 55 entries
        for (qsizetype i = 1; i < reports.size(); ++i)
            QVERIFY(reports[i].files + reports[i].folders > reports[i - 1].files + reports[i - 1].folders);

        OperationContext cancelled;
        auto c = calculateFolderSize(provider, root, cancelled, [&](const FolderSize&) { cancelled.cancel(); }, 1);
        QVERIFY(!c);
        QVERIFY(c.error().isCancelled());
    }
};

QTEST_GUILESS_MAIN(TestFolderSize)
#include "tst_foldersize.moc"
