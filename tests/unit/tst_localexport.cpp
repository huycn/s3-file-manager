// Downloads for dragging S3 items to other applications (task 10.7): exportToLocal() keeps
// the folder structure, never writes outside the target folder, honours versions, refuses
// too much data up front and can be cancelled.

#include "common/MemoryProvider.h"
#include "core/OperationContext.h"
#include "core/TransferParams.h"
#include "transfer/LocalExport.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace s3fm;
using test::MemoryProvider;

namespace {

// Records the version each download asked for.
class RecordingProvider : public MemoryProvider
{
public:
    using MemoryProvider::MemoryProvider;
    QStringList versions;
    VoidResult download(const Location& from, const QString& localFile, OperationContext& ctx) override
    {
        versions.push_back(from.key() + u'@' + (ctx.params() ? ctx.params()->sourceVersionId : QString()));
        return MemoryProvider::download(from, localFile, ctx);
    }
};

Entry fileEntry(const MemoryProvider& p, const QString& key, qint64 size)
{
    Entry e;
    e.location = p.loc(QStringLiteral("b"), key);
    e.name = e.location.name();
    e.size = size;
    return e;
}

Entry dirEntry(const MemoryProvider& p, const QString& key)
{
    Entry e;
    e.location = p.loc(QStringLiteral("b"), key);
    e.name = e.location.name();
    e.type = Entry::Type::Directory;
    return e;
}

QStringList tree(const QString& dir)
{
    QStringList out;
    QDirIterator it(dir, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext())
        out.push_back(QDir(dir).relativeFilePath(it.next()));
    out.sort();
    return out;
}

QByteArray read(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
}

} // namespace

class TestLocalExport : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void safeNames()
    {
        QCOMPARE(safeLocalName(QStringLiteral("a.txt")), QStringLiteral("a.txt"));
        QCOMPARE(safeLocalName(QStringLiteral("..")), QStringLiteral("_"));
        QCOMPARE(safeLocalName(QStringLiteral(".")), QStringLiteral("_"));
        QCOMPARE(safeLocalName(QString()), QStringLiteral("_"));
        QCOMPARE(safeLocalName(QStringLiteral("a\\b")), QStringLiteral("a_b"));
        QCOMPARE(safeLocalName(QStringLiteral("x\ny")), QStringLiteral("x_y"));
        QCOMPARE(safeLocalName(QStringLiteral(".hidden")), QStringLiteral(".hidden"));
    }

    void filesAndFolders()
    {
        RecordingProvider p(QStringLiteral("m"));
        p.addBucket(QStringLiteral("b"));
        p.put(QStringLiteral("b"), QStringLiteral("top.txt"), "top");
        p.put(QStringLiteral("b"), QStringLiteral("docs/a.txt"), "aaa");
        p.put(QStringLiteral("b"), QStringLiteral("docs/sub/b.txt"), "bb");
        p.put(QStringLiteral("b"), QStringLiteral("docs/empty/"), {});
        // Keys that would escape the folder or have empty segments.
        p.put(QStringLiteral("b"), QStringLiteral("docs/../evil.txt"), "x");
        p.put(QStringLiteral("b"), QStringLiteral("docs//double.txt"), "d");

        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString out = tmp.path() + QStringLiteral("/out");
        QVERIFY(QDir().mkpath(out));
        ExportProgress progress;
        OperationContext ctx;
        auto r = exportToLocal(p, {fileEntry(p, QStringLiteral("top.txt"), 3), dirEntry(p, QStringLiteral("docs/"))},
                               out, ctx, &progress);
        QVERIFY2(r, r ? "" : qPrintable(r.error().toString()));
        QCOMPARE(*r, QStringList({out + QStringLiteral("/top.txt"), out + QStringLiteral("/docs")}));
        QCOMPARE(tree(out), QStringList({QStringLiteral("docs"), QStringLiteral("docs/_"),
                                         QStringLiteral("docs/_/evil.txt"), QStringLiteral("docs/a.txt"),
                                         QStringLiteral("docs/double.txt"), QStringLiteral("docs/empty"),
                                         QStringLiteral("docs/sub"), QStringLiteral("docs/sub/b.txt"),
                                         QStringLiteral("top.txt")}));
        QCOMPARE(read(out + QStringLiteral("/docs/sub/b.txt")), QByteArray("bb"));
        QCOMPARE(read(out + QStringLiteral("/top.txt")), QByteArray("top"));
        QVERIFY(!QFile::exists(tmp.path() + QStringLiteral("/evil.txt")));
        QCOMPARE(progress.bytesTotal.load(), 3 + 3 + 2 + 1 + 1);
        QCOMPARE(progress.bytesDone.load(), progress.bytesTotal.load());
        QCOMPARE(progress.filesTotal.load(), 5);
        QCOMPARE(progress.filesDone.load(), 5);
    }

    void versions()
    {
        RecordingProvider p(QStringLiteral("m"));
        p.addBucket(QStringLiteral("b"));
        p.put(QStringLiteral("b"), QStringLiteral("v.txt"), "v");
        Entry old = fileEntry(p, QStringLiteral("v.txt"), 1);
        old.versionId = QStringLiteral("v1");
        old.isLatest = false;
        Entry current = old;
        current.versionId = QStringLiteral("v2");
        current.isLatest = true;
        Entry marker = old;
        marker.isDeleteMarker = true;

        QTemporaryDir tmp;
        OperationContext ctx;
        auto r = exportToLocal(p, {old, marker}, tmp.path(), ctx);
        QVERIFY(r);
        QCOMPARE(r->size(), 1); // the delete marker has no content
        QTemporaryDir tmp2;
        QVERIFY(exportToLocal(p, {current}, tmp2.path(), ctx));
        QCOMPARE(p.versions, QStringList({QStringLiteral("v.txt@v1"), QStringLiteral("v.txt@")}));
    }

    void limitAndCancel()
    {
        RecordingProvider p(QStringLiteral("m"));
        p.addBucket(QStringLiteral("b"));
        for (int i = 0; i < 10; ++i)
            p.put(QStringLiteral("b"), QStringLiteral("big/f%1").arg(i), QByteArray(100, 'x'));

        QTemporaryDir tmp;
        OperationContext ctx;
        // Nothing is downloaded when the total is too large.
        auto r = exportToLocal(p, {dirEntry(p, QStringLiteral("big/"))}, tmp.path(), ctx, nullptr, 999);
        QVERIFY(!r);
        QCOMPARE(r.error().code, ErrorCode::InvalidArgument);
        QVERIFY(p.versions.isEmpty());
        auto file = exportToLocal(p, {fileEntry(p, QStringLiteral("big/f1"), 100)}, tmp.path(), ctx, nullptr, 99);
        QVERIFY(!file);
        QVERIFY(p.versions.isEmpty());
        QVERIFY(exportToLocal(p, {dirEntry(p, QStringLiteral("big/"))}, tmp.path(), ctx, nullptr, 1000));
        QCOMPARE(p.versions.size(), 10);

        OperationContext cancelled;
        cancelled.cancel();
        QTemporaryDir tmp2;
        auto c = exportToLocal(p, {dirEntry(p, QStringLiteral("big/"))}, tmp2.path(), cancelled);
        QVERIFY(!c);
        QVERIFY(c.error().isCancelled());
    }
};

QTEST_GUILESS_MAIN(TestLocalExport)
#include "tst_localexport.moc"
