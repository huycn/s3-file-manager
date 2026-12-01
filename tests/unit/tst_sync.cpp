// Folder synchronization: planning (pairing, proposed actions per direction, filters,
// conflicts), editing actions, building transfer requests, and running them through the
// transfer queue between the local disk and an in-memory S3-like provider.

#include "common/MemoryProvider.h"
#include "core/ProviderRegistry.h"
#include "providers/ContentCompare.h"
#include "providers/local/LocalProvider.h"
#include "transfer/Sync.h"
#include "transfer/TransferJob.h"
#include "transfer/TransferQueue.h"
#include "transfer/TransferStore.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>

using namespace s3fm;
using test::MemoryProvider;

namespace {

const QDateTime kOld = QDateTime(QDate(2026, 1, 1), QTime(12, 0), QTimeZone::UTC);
const QDateTime kNew = kOld.addDays(1);

void writeFile(const QString& path, const QByteArray& data, const QDateTime& mtime = kOld)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
    f.flush(); // closing would write again and reset the time
    QVERIFY(f.setFileTime(mtime, QFileDevice::FileModificationTime));
}

QByteArray readFile(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

const SyncItem* find(const SyncPlan& plan, const QString& path)
{
    for (const SyncItem& item : plan.items) {
        if (item.path == path)
            return &item;
    }
    return nullptr;
}

qsizetype indexOf(const SyncPlan& plan, const QString& path)
{
    for (qsizetype i = 0; i < plan.items.size(); ++i) {
        if (plan.items[i].path == path)
            return i;
    }
    return -1;
}

QString actionName(SyncAction a)
{
    switch (a) {
    case SyncAction::None:
        return QStringLiteral("none");
    case SyncAction::CopyToRight:
        return QStringLiteral("->");
    case SyncAction::CopyToLeft:
        return QStringLiteral("<-");
    case SyncAction::DeleteRight:
        return QStringLiteral("del-right");
    case SyncAction::DeleteLeft:
        return QStringLiteral("del-left");
    }
    return {};
}

// "path:action" for every item, in plan order.
QStringList actions(const SyncPlan& plan)
{
    QStringList out;
    for (const SyncItem& item : plan.items)
        out.push_back(item.path + u':' + actionName(item.action));
    return out;
}

QStringList paths(const QList<Location>& locations, const Location& root)
{
    QStringList out;
    for (const Location& l : locations)
        out.push_back(root.relativePathTo(l)); // local folder locations carry no trailing '/'

    out.sort();
    return out;
}

QStringList paths(const EntryList& entries, const Location& root)
{
    QStringList out;
    for (const Entry& e : entries)
        out.push_back(root.relativePathTo(e.location) + (e.isDirectory() ? QStringLiteral("/") : QString()));
    out.sort();
    return out;
}

} // namespace

class TestSync : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    ProviderRegistry m_registry;
    std::shared_ptr<LocalProvider> m_local = std::make_shared<LocalProvider>();
    std::shared_ptr<MemoryProvider> m_mem;
    QString L;
    QString R;

    Location left() const { return Location::local(L).asDirectory(); }
    Location right() const { return Location::local(R).asDirectory(); }

    SyncPlan plan(const SyncOptions& options) { return plan(*m_local, left(), *m_local, right(), options); }
    SyncPlan plan(Provider& lp, const Location& l, Provider& rp, const Location& r,
                  const SyncOptions& options)
    {
        OperationContext ctx;
        auto result = planSync(lp, l, rp, r, options, makeContentComparer(&m_registry), ctx);
        if (!result)
            qWarning("planSync failed: %s", qPrintable(result.error().toString()));
        return result ? result.value() : SyncPlan{};
    }

    // Typical pair of folders:
    //   new.txt        left only
    //   changed.txt    left newer and bigger
    //   same.txt       identical
    //   rnewer.txt     same size, right newer (uploaded later)
    //   rdiff.txt      same size and time, different content
    //   extra.txt      right only
    //   sub/x.txt      left-only folder
    //   empty/         left-only empty folder
    //   old/y.txt      right-only folder
    void makeTypicalTree()
    {
        writeFile(L + QStringLiteral("/new.txt"), "new");
        writeFile(L + QStringLiteral("/changed.txt"), "changed!", kNew);
        writeFile(R + QStringLiteral("/changed.txt"), "changed");
        writeFile(L + QStringLiteral("/same.txt"), "same");
        writeFile(R + QStringLiteral("/same.txt"), "same");
        writeFile(L + QStringLiteral("/rnewer.txt"), "upload");
        writeFile(R + QStringLiteral("/rnewer.txt"), "upload", kNew);
        writeFile(L + QStringLiteral("/rdiff.txt"), "aaaa");
        writeFile(R + QStringLiteral("/rdiff.txt"), "bbbb");
        writeFile(R + QStringLiteral("/extra.txt"), "extra");
        writeFile(L + QStringLiteral("/sub/x.txt"), "x");
        QDir().mkpath(L + QStringLiteral("/empty"));
        writeFile(R + QStringLiteral("/old/y.txt"), "y");
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_tmp.isValid());
        m_registry.setLocalProvider(m_local);
        m_registry.setS3Factory(
            [this](const QString& id) -> std::shared_ptr<Provider> { return id == u"m" ? m_mem : nullptr; });
    }

    void init()
    {
        m_mem = std::make_shared<MemoryProvider>(QStringLiteral("m"));
        m_mem->addBucket(QStringLiteral("bucket"));
        m_registry.invalidateConnection(QStringLiteral("m"));
        QDir(m_tmp.path()).removeRecursively();
        L = m_tmp.path() + QStringLiteral("/left");
        R = m_tmp.path() + QStringLiteral("/right");
        QDir().mkpath(L);
        QDir().mkpath(R);
    }

    // --- planning ------------------------------------------------------------

    void oneWayProposals()
    {
        makeTypicalTree();
        const SyncPlan p = plan({});
        QCOMPARE(actions(p), (QStringList{
                                 QStringLiteral("changed.txt:->"),
                                 QStringLiteral("empty:->"),
                                 QStringLiteral("extra.txt:none"),
                                 QStringLiteral("new.txt:->"),
                                 QStringLiteral("old:none"),
                                 QStringLiteral("old/y.txt:none"),
                                 QStringLiteral("rdiff.txt:->"),
                                 QStringLiteral("rnewer.txt:none"),
                                 QStringLiteral("same.txt:none"),
                                 QStringLiteral("sub:->"),
                                 QStringLiteral("sub/x.txt:->"),
                             }));
        QCOMPARE(find(p, QStringLiteral("rdiff.txt"))->content, ContentVerdict::Different);
        QCOMPARE(find(p, QStringLiteral("same.txt"))->content, ContentVerdict::Same);
        QCOMPARE(find(p, QStringLiteral("sub/x.txt"))->parent, int(indexOf(p, QStringLiteral("sub"))));
        QCOMPARE(find(p, QStringLiteral("sub/x.txt"))->depth, 1);
        QCOMPARE(find(p, QStringLiteral("old"))->stateText(), QStringLiteral("only right"));
        QCOMPARE(find(p, QStringLiteral("changed.txt"))->stateText(), QStringLiteral("left newer"));

        const SyncSummary s = summarizeSync(p);
        QCOMPARE(s.copyRightFiles, 4); // changed, new, rdiff, sub/x
        QCOMPARE(s.copyRightBytes, qint64(8 + 3 + 4 + 1));
        QCOMPARE(s.createRightDirs, 2);
        QCOMPARE(s.deleteRight, 0);
        QCOMPARE(s.same, 2); // same.txt, and rnewer.txt by content
        QVERIFY(s.hasWork());
    }

    void destinationNewerButDifferentIsCopied()
    {
        // One-way: a newer destination file is kept only when it looks like the same file.
        writeFile(L + QStringLiteral("/a.txt"), "short");
        writeFile(R + QStringLiteral("/a.txt"), "longer text", kNew);
        writeFile(L + QStringLiteral("/b.txt"), "1111");
        writeFile(R + QStringLiteral("/b.txt"), "2222", kNew);
        SyncPlan p = plan({});
        QCOMPARE(find(p, QStringLiteral("a.txt"))->action, SyncAction::CopyToRight); // size differs
        QCOMPARE(find(p, QStringLiteral("b.txt"))->action, SyncAction::CopyToRight); // content differs

        SyncOptions noContent;
        noContent.compare.compareContent = false;
        p = plan(noContent);
        QCOMPARE(find(p, QStringLiteral("a.txt"))->action, SyncAction::CopyToRight);
        QCOMPARE(find(p, QStringLiteral("b.txt"))->action, SyncAction::None); // same size, destination newer
    }

    void mirrorDeletesExtraneous()
    {
        makeTypicalTree();
        SyncOptions o;
        o.deleteExtraneous = true;
        const SyncPlan p = plan(o);
        QCOMPARE(find(p, QStringLiteral("extra.txt"))->action, SyncAction::DeleteRight);
        QCOMPARE(find(p, QStringLiteral("old"))->action, SyncAction::DeleteRight);
        QCOMPARE(find(p, QStringLiteral("old/y.txt"))->action, SyncAction::DeleteRight);

        const QList<TransferRequest> requests = syncRequests(p);
        QCOMPARE(requests.size(), 1);
        const TransferRequest& r = requests.first();
        QCOMPARE(r.kind, TransferKind::Sync);
        QCOMPARE(r.sourceRoot, left());
        QCOMPARE(r.destination, right());
        QCOMPARE(r.options.conflict, ConflictPolicy::Overwrite);
        // The folder goes as a whole; its contents are not listed again.
        QCOMPARE(paths(r.removals, right()),
                 (QStringList{QStringLiteral("extra.txt"), QStringLiteral("old/")}));
        QCOMPARE(
            paths(r.targets, right()),
            (QStringList{QStringLiteral("changed.txt"), QStringLiteral("empty"), QStringLiteral("new.txt"),
                         QStringLiteral("rdiff.txt"), QStringLiteral("sub"), QStringLiteral("sub/x.txt")}));
        QCOMPARE(r.sources.size(), r.targets.size());
        for (qsizetype i = 0; i < r.sources.size(); ++i)
            QCOMPARE(left().relativePathTo(r.sources[i].location), right().relativePathTo(r.targets[i]));
    }

    void rightToLeft()
    {
        makeTypicalTree();
        SyncOptions o;
        o.direction = SyncDirection::RightToLeft;
        o.deleteExtraneous = true;
        const SyncPlan p = plan(o);
        QCOMPARE(actions(p), (QStringList{
                                 QStringLiteral("changed.txt:<-"), // left newer, but the sizes differ
                                 QStringLiteral("empty:del-left"),
                                 QStringLiteral("extra.txt:<-"),
                                 QStringLiteral("new.txt:del-left"),
                                 QStringLiteral("old:<-"),
                                 QStringLiteral("old/y.txt:<-"),
                                 QStringLiteral("rdiff.txt:<-"),
                                 QStringLiteral("rnewer.txt:none"), // identical content
                                 QStringLiteral("same.txt:none"),
                                 QStringLiteral("sub:del-left"),
                                 QStringLiteral("sub/x.txt:del-left"),
                             }));
        const QList<TransferRequest> requests = syncRequests(p);
        QCOMPARE(requests.size(), 1);
        QCOMPARE(requests.first().sourceRoot, right());
        QCOMPARE(requests.first().destination, left());
        QCOMPARE(paths(requests.first().removals, left()),
                 (QStringList{QStringLiteral("empty/"), QStringLiteral("new.txt"), QStringLiteral("sub/")}));
    }

    void twoWay()
    {
        makeTypicalTree();
        writeFile(L + QStringLiteral("/both/l.txt"), "l");
        writeFile(R + QStringLiteral("/both/r.txt"), "r");
        SyncOptions o;
        o.direction = SyncDirection::Both;
        o.deleteExtraneous = true; // ignored both ways
        SyncPlan p = plan(o);
        QCOMPARE(actions(p), (QStringList{
                                 QStringLiteral("both:none"),
                                 QStringLiteral("both/l.txt:->"),
                                 QStringLiteral("both/r.txt:<-"),
                                 QStringLiteral("changed.txt:->"),
                                 QStringLiteral("empty:->"),
                                 QStringLiteral("extra.txt:<-"),
                                 QStringLiteral("new.txt:->"),
                                 QStringLiteral("old:<-"),
                                 QStringLiteral("old/y.txt:<-"),
                                 QStringLiteral("rdiff.txt:none"), // same time, different content: conflict
                                 QStringLiteral("rnewer.txt:none"),
                                 QStringLiteral("same.txt:none"),
                                 QStringLiteral("sub:->"),
                                 QStringLiteral("sub/x.txt:->"),
                             }));
        QVERIFY(find(p, QStringLiteral("rdiff.txt"))->isConflict());
        QCOMPARE(summarizeSync(p).conflicts, 1);
        const QList<TransferRequest> requests = syncRequests(p);
        QCOMPARE(requests.size(), 2);
        QCOMPARE(requests[0].destination, right());
        QCOMPARE(requests[1].destination, left());
        QVERIFY(requests[0].removals.isEmpty());
        QVERIFY(requests[1].removals.isEmpty());
        QCOMPARE(paths(requests[1].targets, left()),
                 (QStringList{QStringLiteral("both/r.txt"), QStringLiteral("extra.txt"),
                              QStringLiteral("old"), QStringLiteral("old/y.txt")}));

        // Without content checks, a time difference alone decides.
        o.compare.compareContent = false;
        p = plan(o);
        QCOMPARE(find(p, QStringLiteral("rnewer.txt"))->action, SyncAction::CopyToLeft);
    }

    void fileVersusFolder()
    {
        writeFile(L + QStringLiteral("/thing"), "file");
        writeFile(R + QStringLiteral("/thing/inside.txt"), "inside");
        SyncPlan p = plan({});
        QVERIFY(find(p, QStringLiteral("thing"))->isConflict());
        QCOMPARE(find(p, QStringLiteral("thing"))->action, SyncAction::None);
        QCOMPARE(find(p, QStringLiteral("thing"))->stateText(), QStringLiteral("file vs. folder"));
        QVERIFY(syncRequests(p).isEmpty());

        // A mirror replaces the folder by the file.
        SyncOptions o;
        o.deleteExtraneous = true;
        p = plan(o);
        QCOMPARE(find(p, QStringLiteral("thing"))->action, SyncAction::CopyToRight);
        const QList<TransferRequest> requests = syncRequests(p);
        QCOMPARE(requests.size(), 1);
        QCOMPARE(paths(requests.first().removals, right()), QStringList{QStringLiteral("thing/")});
        QCOMPARE(paths(requests.first().targets, right()), QStringList{QStringLiteral("thing")});
    }

    void filters()
    {
        writeFile(L + QStringLiteral("/keep.txt"), "k");
        writeFile(L + QStringLiteral("/skip.log"), "s");
        writeFile(L + QStringLiteral("/cache/c.txt"), "c");
        writeFile(R + QStringLiteral("/logs/a.log"), "a");  // excluded: protects its folder
        writeFile(R + QStringLiteral("/logs/b.txt"), "b");  // deleted on its own
        writeFile(R + QStringLiteral("/gone/g.txt"), "g");  // nothing excluded: whole folder
        writeFile(R + QStringLiteral("/cache/z.txt"), "z"); // excluded folder: untouched
        SyncOptions o;
        o.deleteExtraneous = true;
        o.exclude = {QStringLiteral("*.log"), QStringLiteral("cache")};
        const SyncPlan p = plan(o);
        QCOMPARE(actions(p), (QStringList{
                                 QStringLiteral("gone:del-right"),
                                 QStringLiteral("gone/g.txt:del-right"),
                                 QStringLiteral("keep.txt:->"),
                                 QStringLiteral("logs:none"),
                                 QStringLiteral("logs/b.txt:del-right"),
                             }));
        QVERIFY(find(p, QStringLiteral("logs"))->excludedRight);
        QVERIFY(!isSyncActionValid(*find(p, QStringLiteral("logs")), SyncAction::DeleteRight));
        QCOMPARE(paths(syncRequests(p).first().removals, right()),
                 (QStringList{QStringLiteral("gone/"), QStringLiteral("logs/b.txt")}));

        // Include patterns: folders without a matching file disappear.
        SyncOptions inc;
        inc.include = {QStringLiteral("*.txt")};
        writeFile(L + QStringLiteral("/logsonly/x.log"), "x");
        const SyncPlan q = plan(inc);
        QVERIFY(!find(q, QStringLiteral("logsonly")));
        QVERIFY(find(q, QStringLiteral("cache/c.txt")));
        QVERIFY(!find(q, QStringLiteral("skip.log")));
    }

    void caseInsensitivePairs()
    {
        writeFile(L + QStringLiteral("/Docs/A.txt"), "a");
        writeFile(R + QStringLiteral("/docs/a.txt"), "a");
        writeFile(L + QStringLiteral("/Docs/new.txt"), "n");
        SyncOptions o;
        o.compare.caseSensitivity = Qt::CaseInsensitive;
        const SyncPlan p = plan(o);
        QCOMPARE(actions(p), (QStringList{QStringLiteral("Docs:none"), QStringLiteral("Docs/A.txt:none"),
                                          QStringLiteral("Docs/new.txt:->")}));
        // New files land in the destination's spelling of the folder.
        const QList<TransferRequest> requests = syncRequests(p);
        QCOMPARE(
            requests.first().targets,
            QList<Location>{right().child(QStringLiteral("docs"), true).child(QStringLiteral("new.txt"))});
    }

    void orderKeepsFoldersBeforeContents()
    {
        writeFile(L + QStringLiteral("/a/z.txt"), "z");
        writeFile(L + QStringLiteral("/a-b.txt"), "ab");
        writeFile(L + QStringLiteral("/a/b/c.txt"), "c");
        const SyncPlan p = plan({});
        QCOMPARE(actions(p), (QStringList{QStringLiteral("a:->"), QStringLiteral("a/b:->"),
                                          QStringLiteral("a/b/c.txt:->"), QStringLiteral("a/z.txt:->"),
                                          QStringLiteral("a-b.txt:->")}));
        QCOMPARE(p.subtreeEnd(0), 4);
        QCOMPARE(p.subtreeEnd(1), 3);
        QCOMPARE(p.subtreeEnd(4), 5);
    }

    void emptySidesAndNothingToDo()
    {
        SyncPlan p = plan({});
        QVERIFY(p.items.isEmpty());
        QCOMPARE(summarizeSync(p).toString(), QStringLiteral("Nothing to do"));
        writeFile(L + QStringLiteral("/same.txt"), "s");
        writeFile(R + QStringLiteral("/same.txt"), "s");
        p = plan({});
        QVERIFY(!summarizeSync(p).hasWork());
        // No translations are loaded here, so the plural shows as "file(s)".
        QVERIFY(summarizeSync(p).toString().startsWith(QStringLiteral("Nothing to do: 1 identical file")));
        QVERIFY(syncRequests(p).isEmpty());
    }

    void cancel()
    {
        makeTypicalTree();
        OperationContext ctx;
        ctx.cancel();
        auto r = planSync(*m_local, left(), *m_local, right(), {}, {}, ctx);
        QVERIFY(!r);
        QVERIFY(r.error().isCancelled());
    }

    // --- editing actions -----------------------------------------------------

    void editActions()
    {
        makeTypicalTree();
        SyncPlan p = plan({});
        const qsizetype sub = indexOf(p, QStringLiteral("sub"));
        const qsizetype old = indexOf(p, QStringLiteral("old"));
        const qsizetype same = indexOf(p, QStringLiteral("same.txt"));

        // Skipping a folder skips its contents; resetting brings back the proposal.
        QCOMPARE(setSyncAction(p, sub, SyncAction::None), sub + 2);
        QCOMPARE(find(p, QStringLiteral("sub/x.txt"))->action, SyncAction::None);
        QCOMPARE(resetSyncAction(p, sub), sub + 2);
        QCOMPARE(find(p, QStringLiteral("sub/x.txt"))->action, SyncAction::CopyToRight);

        // A right-only folder can be copied back or deleted, with its contents.
        setSyncAction(p, old, SyncAction::CopyToLeft);
        QCOMPARE(find(p, QStringLiteral("old/y.txt"))->action, SyncAction::CopyToLeft);
        setSyncAction(p, old, SyncAction::DeleteRight);
        QCOMPARE(find(p, QStringLiteral("old/y.txt"))->action, SyncAction::DeleteRight);
        QVERIFY(!isSyncActionValid(p.items[old], SyncAction::CopyToRight));
        QVERIFY(!isSyncActionValid(p.items[old], SyncAction::DeleteLeft));

        // Identical files can still be forced either way.
        QVERIFY(isSyncActionValid(p.items[same], SyncAction::CopyToLeft));
        setSyncAction(p, same, SyncAction::CopyToLeft);

        const QList<TransferRequest> requests = syncRequests(p);
        QCOMPARE(requests.size(), 2);
        QCOMPARE(paths(requests[0].removals, right()), QStringList{QStringLiteral("old/")});
        QCOMPARE(paths(requests[1].targets, left()), QStringList{QStringLiteral("same.txt")});
    }

    void folderDeletedWhileContentsCopiedIn()
    {
        // Deleting a folder on the right while a new file is copied into it: the folder goes
        // first, then the copy recreates it.
        writeFile(L + QStringLiteral("/d/new.txt"), "n");
        writeFile(R + QStringLiteral("/d/old.txt"), "o");
        SyncOptions o;
        o.direction = SyncDirection::Both;
        SyncPlan p = plan(o);
        setSyncAction(p, indexOf(p, QStringLiteral("d/old.txt")), SyncAction::DeleteRight);
        const QList<TransferRequest> requests = syncRequests(p);
        QCOMPARE(requests.size(), 1);
        QCOMPARE(paths(requests.first().removals, right()), QStringList{QStringLiteral("d/old.txt")});
        QCOMPARE(paths(requests.first().targets, right()), QStringList{QStringLiteral("d/new.txt")});
    }

    void requestJsonRoundTrip()
    {
        makeTypicalTree();
        SyncOptions o;
        o.deleteExtraneous = true;
        const TransferRequest r = syncRequests(plan(o)).first();
        const TransferRequest back =
            TransferRequest::fromJson(QJsonDocument::fromJson(QJsonDocument(r.toJson()).toJson()).object());
        QCOMPARE(back.kind, TransferKind::Sync);
        QCOMPARE(back.sourceRoot, r.sourceRoot);
        QCOMPARE(back.destination, r.destination);
        QCOMPARE(back.targets, r.targets);
        QCOMPARE(paths(back.removals, right()), paths(r.removals, right()));
        QCOMPARE(back.sources.size(), r.sources.size());
    }

    // --- running -------------------------------------------------------------

    void runLocalMirror()
    {
        makeTypicalTree();
        SyncOptions o;
        o.deleteExtraneous = true;
        TransferQueue queue(&m_registry);
        TransferJob* job = queue.enqueue(syncRequests(plan(o)).first());
        QVERIFY(QTest::qWaitFor([job] { return job->isFinished(); }, 10000));
        QCOMPARE(job->state(), JobState::Done);
        QCOMPARE(job->title(),
                 QStringLiteral("Synchronize %1 to %2").arg(left().displayString(), right().displayString()));
        QCOMPARE(job->progress().filesTotal, 4);

        QCOMPARE(readFile(R + QStringLiteral("/new.txt")), QByteArray("new"));
        QCOMPARE(readFile(R + QStringLiteral("/changed.txt")), QByteArray("changed!"));
        QCOMPARE(readFile(R + QStringLiteral("/rdiff.txt")), QByteArray("aaaa"));
        QCOMPARE(readFile(R + QStringLiteral("/sub/x.txt")), QByteArray("x"));
        QVERIFY(QFileInfo(R + QStringLiteral("/empty")).isDir());
        QVERIFY(!QFileInfo::exists(R + QStringLiteral("/extra.txt")));
        QVERIFY(!QFileInfo::exists(R + QStringLiteral("/old")));

        // Nothing left to do afterwards.
        const SyncPlan again = plan(o);
        QVERIFY2(!summarizeSync(again).hasWork(), qPrintable(actions(again).join(u' ')));
    }

    void runFileReplacesFolder()
    {
        writeFile(L + QStringLiteral("/thing"), "file");
        writeFile(R + QStringLiteral("/thing/inside.txt"), "inside");
        SyncOptions o;
        o.deleteExtraneous = true;
        TransferQueue queue(&m_registry);
        TransferJob* job = queue.enqueue(syncRequests(plan(o)).first());
        QVERIFY(QTest::qWaitFor([job] { return job->isFinished(); }, 10000));
        QCOMPARE(job->state(), JobState::Done);
        QCOMPARE(readFile(R + QStringLiteral("/thing")), QByteArray("file"));
    }

    void runToRemoteAndBack()
    {
        // Local -> S3-like provider and back, both ways at once.
        writeFile(L + QStringLiteral("/up.txt"), "up");
        writeFile(L + QStringLiteral("/dir/deep.txt"), "deep");
        QDir().mkpath(L + QStringLiteral("/emptydir"));
        m_mem->put(QStringLiteral("bucket"), QStringLiteral("base/down.txt"), "down");
        m_mem->put(QStringLiteral("bucket"), QStringLiteral("base/remote/r.txt"), "r");
        const Location remote = m_mem->loc(QStringLiteral("bucket"), QStringLiteral("base/"));
        SyncOptions o;
        o.direction = SyncDirection::Both;
        const QList<TransferRequest> requests = syncRequests(plan(*m_local, left(), *m_mem, remote, o));
        QCOMPARE(requests.size(), 2);
        TransferQueue queue(&m_registry);
        TransferJob* up = queue.enqueue(requests[0]);
        TransferJob* down = queue.enqueue(requests[1]);
        QVERIFY(QTest::qWaitFor([&] { return up->isFinished() && down->isFinished(); }, 10000));
        QCOMPARE(up->state(), JobState::Done);
        QCOMPARE(down->state(), JobState::Done);
        QCOMPARE(m_mem->get(QStringLiteral("bucket"), QStringLiteral("base/up.txt")), QByteArray("up"));
        QCOMPARE(m_mem->get(QStringLiteral("bucket"), QStringLiteral("base/dir/deep.txt")),
                 QByteArray("deep"));
        QVERIFY(m_mem->has(QStringLiteral("bucket"), QStringLiteral("base/emptydir/"))); // marker
        QCOMPARE(readFile(L + QStringLiteral("/down.txt")), QByteArray("down"));
        QCOMPARE(readFile(L + QStringLiteral("/remote/r.txt")), QByteArray("r"));
    }

    void runDeletesOnlyOnRemote()
    {
        m_mem->put(QStringLiteral("bucket"), QStringLiteral("base/a.txt"), "a");
        m_mem->put(QStringLiteral("bucket"), QStringLiteral("base/folder/b.txt"), "b");
        m_mem->put(QStringLiteral("bucket"), QStringLiteral("keep.txt"), "k");
        const Location remote = m_mem->loc(QStringLiteral("bucket"), QStringLiteral("base/"));
        SyncOptions o;
        o.deleteExtraneous = true;
        const QList<TransferRequest> requests = syncRequests(plan(*m_local, left(), *m_mem, remote, o));
        QCOMPARE(requests.size(), 1);
        QVERIFY(requests.first().sources.isEmpty());
        TransferQueue queue(&m_registry);
        TransferJob* job = queue.enqueue(requests.first());
        QVERIFY(QTest::qWaitFor([job] { return job->isFinished(); }, 10000));
        QCOMPARE(job->state(), JobState::Done);
        QCOMPARE(m_mem->keys(QStringLiteral("bucket")), QStringList{QStringLiteral("keep.txt")});
    }

    void persistedSyncJobResumes()
    {
        // A sync job interrupted mid-way (like quitting the app) continues after a restart.
        for (int i = 0; i < 4; ++i)
            writeFile(L + QStringLiteral("/f%1.txt").arg(i), QByteArray::number(i));
        m_mem->put(QStringLiteral("bucket"), QStringLiteral("base/extra.txt"), "x");
        const Location remote = m_mem->loc(QStringLiteral("bucket"), QStringLiteral("base/"));
        SyncOptions o;
        o.deleteExtraneous = true;
        const TransferRequest request = syncRequests(plan(*m_local, left(), *m_mem, remote, o)).first();
        QCOMPARE(request.removals.size(), 1);

        QTemporaryDir state;
        TransferSettings settings;
        settings.filesPerJob = 1;
        {
            TransferQueue queue(&m_registry);
            queue.setSettings(settings);
            queue.setStore(std::make_shared<TransferStore>(state.path()));
            m_mem->uploadDelayMs = 150;
            queue.enqueue(request);
            QVERIFY(QTest::qWaitFor([&] { return m_mem->uploadCount >= 1; }, 5000));
        }
        QVERIFY(m_mem->uploadCount < 4);
        QVERIFY(!m_mem->has(QStringLiteral("bucket"), QStringLiteral("base/extra.txt")));

        m_mem->uploadDelayMs = 0;
        TransferQueue queue(&m_registry);
        queue.setSettings(settings);
        queue.setStore(std::make_shared<TransferStore>(state.path()));
        QCOMPARE(queue.restore(), 1);
        TransferJob* job = queue.jobs().first();
        QCOMPARE(job->kind(), TransferKind::Sync);
        QCOMPARE(job->request().removals.size(), 1);
        queue.resume(job);
        QVERIFY(QTest::qWaitFor([job] { return job->isFinished(); }, 10000));
        QCOMPARE(job->state(), JobState::Done);
        for (int i = 0; i < 4; ++i)
            QCOMPARE(m_mem->get(QStringLiteral("bucket"), QStringLiteral("base/f%1.txt").arg(i)),
                     QByteArray::number(i));
        QVERIFY(m_mem->uploadCount <= 5); // finished files are not sent again
    }
};

QTEST_GUILESS_MAIN(TestSync)
#include "tst_sync.moc"
