#include "transfer/Sync.h"

#include "core/Format.h"
#include "core/OperationContext.h"
#include "core/Provider.h"
#include "transfer/TransferMath.h"

#include <QCoreApplication>
#include <QHash>
#include <QSet>

#include <algorithm>
#include <numeric>
#include <optional>

namespace s3fm {

namespace {

struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::Sync)
};

QString foldKey(const QString& path, Qt::CaseSensitivity cs)
{
    return cs == Qt::CaseInsensitive ? path.toCaseFolded() : path;
}

// Sort key that keeps every folder directly in front of its contents: '/' sorts below every
// other character, so "a/b" < "a-b" and "a" < "a/b".
QString orderKey(const QString& folded)
{
    QString key = folded;
    key.replace(u'/', QChar(1));
    return key;
}

QStringList ancestorsOf(const QString& path)
{
    QStringList out;
    for (qsizetype i = path.indexOf(u'/'); i >= 0; i = path.indexOf(u'/', i + 1))
        out.push_back(path.left(i));
    return out;
}

// One side of the sync: everything below the root that passed the filters, by relative path.
struct Side
{
    QList<CompareItem> items;    // in walk order
    QSet<QString> excludedBelow; // folders holding something the filters left out
};

Result<Side> scan(Provider& provider, const Location& root, const transfer::PathFilter& filter,
                  qint64& scanned, OperationContext& ctx)
{
    Side side;
    QStringList skippedDirs; // excluded folders: their contents are skipped
    const Location base = root.asDirectory();
    const VoidResult walked = provider.walk(
        base,
        [&](const Entry& e) {
            const QString rel = base.relativePathTo(e.location);
            if (rel.isEmpty())
                return true;
            if (++scanned % 64 == 0)
                ctx.reportProgress(scanned, -1);
            for (const QString& d : std::as_const(skippedDirs)) {
                if (rel.startsWith(d + u'/'))
                    return true;
            }
            const bool accepted = e.isDirectory() ? filter.acceptsDirectory(rel) : filter.acceptsFile(rel);
            if (!accepted) {
                for (const QString& a : ancestorsOf(rel))
                    side.excludedBelow.insert(a);
                if (e.isDirectory())
                    skippedDirs.push_back(rel);
                return true;
            }
            side.items.push_back({rel, e});
            return true;
        },
        ctx);
    if (!walked)
        return walked.error();

    // With include patterns, folders count only when they hold an included file.
    if (filter.hasInclude()) {
        QSet<QString> needed;
        for (const CompareItem& item : std::as_const(side.items)) {
            if (!item.entry.isDirectory()) {
                for (const QString& a : ancestorsOf(item.key))
                    needed.insert(a);
            }
        }
        side.items.removeIf(
            [&](const CompareItem& item) { return item.entry.isDirectory() && !needed.contains(item.key); });
    }
    return side;
}

bool isLeftToRight(const SyncOptions& o)
{
    return o.direction == SyncDirection::LeftToRight;
}

bool isRightToLeft(const SyncOptions& o)
{
    return o.direction == SyncDirection::RightToLeft;
}

SyncAction propose(const SyncItem& item, const SyncOptions& o)
{
    const bool both = o.direction == SyncDirection::Both;
    const bool toRight = isLeftToRight(o) || both;
    const bool toLeft = isRightToLeft(o) || both;
    auto valid = [&item](SyncAction a) { return isSyncActionValid(item, a) ? a : SyncAction::None; };

    if (item.hasLeft && !item.hasRight) {
        if (toRight)
            return SyncAction::CopyToRight;
        return o.deleteExtraneous ? valid(SyncAction::DeleteLeft) : SyncAction::None;
    }
    if (!item.hasLeft && item.hasRight) {
        if (toLeft)
            return SyncAction::CopyToLeft;
        return o.deleteExtraneous ? valid(SyncAction::DeleteRight) : SyncAction::None;
    }
    switch (item.state) {
    case CompareState::None:
    case CompareState::Same:
    case CompareState::Unique: // not reached: handled above
        return SyncAction::None;
    case CompareState::Conflict:
        if (both || !o.deleteExtraneous)
            return SyncAction::None;
        return valid(isLeftToRight(o) ? SyncAction::CopyToRight : SyncAction::CopyToLeft);
    case CompareState::Newer: // the left side is newer
        if (toRight)
            return SyncAction::CopyToRight;
        return item.contentDiffers() ? SyncAction::CopyToLeft : SyncAction::None;
    case CompareState::Older:
        if (toLeft)
            return SyncAction::CopyToLeft;
        return item.contentDiffers() ? SyncAction::CopyToRight : SyncAction::None;
    case CompareState::Different:
        if (both)
            return SyncAction::None;
        return isLeftToRight(o) ? SyncAction::CopyToRight : SyncAction::CopyToLeft;
    }
    return SyncAction::None;
}

// Location an item has (or will have) on one side: the existing entry when it is of the right
// type, else the parent's location (or the root) plus the name.
Location sideLocation(const SyncPlan& plan, const QList<Location>& computed, qsizetype index, bool right,
                      bool asDirectory)
{
    const SyncItem& item = plan.items[index];
    const bool has = right ? item.hasRight : item.hasLeft;
    const Entry& entry = right ? item.right : item.left;
    if (has && entry.isDirectory() == asDirectory)
        return entry.location;
    const Location base = item.parent >= 0 ? computed[item.parent] : (right ? plan.rightRoot : plan.leftRoot);
    return base.asDirectory().child(item.name(), asDirectory);
}

// Builds the request for one direction (toRight: left is the source).
std::optional<TransferRequest> requestFor(const SyncPlan& plan, bool toRight, const TransferOptions& base)
{
    const SyncAction copy = toRight ? SyncAction::CopyToRight : SyncAction::CopyToLeft;
    const SyncAction del = toRight ? SyncAction::DeleteRight : SyncAction::DeleteLeft;

    TransferRequest r;
    r.kind = TransferKind::Sync;
    r.sourceRoot = (toRight ? plan.leftRoot : plan.rightRoot).asDirectory();
    r.destination = (toRight ? plan.rightRoot : plan.leftRoot).asDirectory();
    r.destinationIsDirectory = true;
    r.options = base;
    r.options.conflict = ConflictPolicy::Overwrite;
    r.options.include.clear(); // filtering happened while planning
    r.options.exclude.clear();

    // Destination locations of folders, so that contents follow a parent's spelling.
    QList<Location> dest(plan.items.size());
    for (qsizetype i = 0; i < plan.items.size(); ++i) {
        const SyncItem& item = plan.items[i];
        const bool hasDest = toRight ? item.hasRight : item.hasLeft;
        const bool sourceIsDir = toRight ? item.leftIsDir() : item.rightIsDir();
        const bool destIsDir = toRight ? item.rightIsDir() : item.leftIsDir();
        const bool asDir = item.action == copy ? sourceIsDir : (hasDest ? destIsDir : item.isDirectory());
        dest[i] = sideLocation(plan, dest, i, toRight, asDir);
    }

    EntryList removals;
    for (qsizetype i = 0; i < plan.items.size(); ++i) {
        const SyncItem& item = plan.items[i];
        const bool hasDest = toRight ? item.hasRight : item.hasLeft;
        const Entry& destEntry = toRight ? item.right : item.left;
        const Entry& srcEntry = toRight ? item.left : item.right;
        if (item.action == copy) {
            if (hasDest && destEntry.isDirectory() != srcEntry.isDirectory())
                removals.push_back(destEntry); // a file replaces a folder or the other way round
            if (hasDest && destEntry.isDirectory() && srcEntry.isDirectory())
                continue; // nothing to create
            r.sources.push_back(srcEntry);
            r.targets.push_back(dest[i]);
        } else if (item.action == del && hasDest) {
            if (destEntry.isDirectory()) {
                // A folder goes as a whole only when everything in it goes too (its contents
                // are dropped from the removals below; copies into it still run afterwards).
                const qsizetype end = plan.subtreeEnd(i);
                bool whole = !(toRight ? item.excludedRight : item.excludedLeft);
                for (qsizetype j = i + 1; whole && j < end; ++j) {
                    const SyncItem& d = plan.items[j];
                    if ((toRight ? d.hasRight : d.hasLeft) && d.action != del)
                        whole = false;
                }
                if (whole)
                    removals.push_back(destEntry);
            } else {
                removals.push_back(destEntry);
            }
        }
    }
    // Leave out anything inside a folder that is removed anyway.
    QList<Location> removedDirs;
    for (const Entry& e : std::as_const(removals)) {
        if (e.isDirectory())
            removedDirs.push_back(e.location.asDirectory());
    }
    for (const Entry& e : std::as_const(removals)) {
        const bool inside = std::any_of(removedDirs.cbegin(), removedDirs.cend(), [&e](const Location& d) {
            return d.isAncestorOf(e.location) && d != e.location.asDirectory();
        });
        if (!inside)
            r.removals.push_back(e);
    }
    if (r.sources.isEmpty() && r.removals.isEmpty())
        return std::nullopt;
    return r;
}

} // namespace

bool SyncItem::contentDiffers() const
{
    if (content == ContentVerdict::Different)
        return true;
    return hasLeft && hasRight && !isDirectory() && left.size >= 0 && right.size >= 0 &&
           left.size != right.size;
}

QString SyncItem::stateText() const
{
    if (hasLeft && !hasRight)
        return Tr::tr("only left");
    if (!hasLeft && hasRight)
        return Tr::tr("only right");
    switch (state) {
    case CompareState::None:
    case CompareState::Unique:
        return {};
    case CompareState::Newer:
        return Tr::tr("left newer");
    case CompareState::Older:
        return Tr::tr("right newer");
    case CompareState::Different:
        return Tr::tr("different");
    case CompareState::Same:
        return content == ContentVerdict::Same ? Tr::tr("identical") : Tr::tr("same size and time");
    case CompareState::Conflict:
        return leftIsDir() ? Tr::tr("folder vs. file") : Tr::tr("file vs. folder");
    }
    return {};
}

qsizetype SyncPlan::subtreeEnd(qsizetype index) const
{
    qsizetype end = index + 1;
    while (end < items.size() && items[end].depth > items[index].depth)
        ++end;
    return end;
}

QString SyncSummary::toString() const
{
    QStringList parts;
    if (copyRightFiles > 0)
        parts.push_back(
            Tr::tr("%n file(s) (%1) to the right", nullptr, copyRightFiles).arg(formatSize(copyRightBytes)));
    if (copyLeftFiles > 0)
        parts.push_back(
            Tr::tr("%n file(s) (%1) to the left", nullptr, copyLeftFiles).arg(formatSize(copyLeftBytes)));
    if (createRightDirs > 0)
        parts.push_back(Tr::tr("%n new folder(s) on the right", nullptr, createRightDirs));
    if (createLeftDirs > 0)
        parts.push_back(Tr::tr("%n new folder(s) on the left", nullptr, createLeftDirs));
    if (deleteRight > 0)
        parts.push_back(Tr::tr("%n to delete on the right", nullptr, deleteRight));
    if (deleteLeft > 0)
        parts.push_back(Tr::tr("%n to delete on the left", nullptr, deleteLeft));
    if (conflicts > 0)
        parts.push_back(Tr::tr("%n conflict(s) skipped", nullptr, conflicts));
    if (parts.isEmpty())
        return same > 0 ? Tr::tr("Nothing to do: %n identical file(s)", nullptr, same)
                        : Tr::tr("Nothing to do");
    return parts.join(Tr::tr(", ", "list separator in the sync summary"));
}

Result<SyncPlan> planSync(Provider& left, const Location& leftRoot, Provider& right,
                          const Location& rightRoot, const SyncOptions& options,
                          const ContentComparer& content, OperationContext& ctx)
{
    const transfer::PathFilter filter(options.include, options.exclude);
    qint64 scanned = 0;
    Result<Side> l = scan(left, leftRoot, filter, scanned, ctx);
    if (!l)
        return l.error();
    if (ctx.isCancelled())
        return Error::cancelled();
    Result<Side> r = scan(right, rightRoot, filter, scanned, ctx);
    if (!r)
        return r.error();

    CompareOptions compare = options.compare;
    compare.includeDirectories = true;
    Result<CompareResult> marks = compareListings(l->items, r->items, compare, content, ctx);
    if (!marks)
        return marks.error();

    SyncPlan plan;
    plan.leftRoot = leftRoot.asDirectory();
    plan.rightRoot = rightRoot.asDirectory();
    plan.options = options;
    plan.unverified = marks->leftSummary.unverified;
    plan.errors = marks->leftSummary.errors;

    const Qt::CaseSensitivity cs = compare.caseSensitivity;
    QHash<QString, qsizetype> byKey; // folded path -> item
    auto itemFor = [&](const QString& path) -> SyncItem& {
        const QString key = foldKey(path, cs);
        auto it = byKey.constFind(key);
        if (it == byKey.cend()) {
            it = byKey.insert(key, plan.items.size());
            plan.items.push_back({});
            plan.items.back().path = path;
        }
        return plan.items[*it];
    };
    for (const CompareItem& c : std::as_const(l->items)) {
        SyncItem& item = itemFor(c.key);
        item.left = c.entry;
        item.hasLeft = true;
        item.excludedLeft = c.entry.isDirectory() && l->excludedBelow.contains(c.key);
        const CompareMark mark = marks->left.value(c.key);
        item.state = mark.state;
        item.content = mark.content;
        item.note = mark.note;
    }
    for (const CompareItem& c : std::as_const(r->items)) {
        SyncItem& item = itemFor(c.key);
        item.right = c.entry;
        item.hasRight = true;
        item.excludedRight = c.entry.isDirectory() && r->excludedBelow.contains(c.key);
        if (!item.hasLeft) {
            const CompareMark mark = marks->right.value(c.key);
            item.state = mark.state;
            item.content = mark.content;
            item.note = mark.note;
        }
    }

    // Pre-order, then link every item to its folder.
    QList<QString> keys;
    keys.reserve(plan.items.size());
    for (const SyncItem& item : std::as_const(plan.items))
        keys.push_back(orderKey(foldKey(item.path, cs)));
    QList<qsizetype> order(plan.items.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&keys](qsizetype a, qsizetype b) { return keys[a] < keys[b]; });
    QList<SyncItem> sorted;
    sorted.reserve(plan.items.size());
    for (qsizetype i : std::as_const(order))
        sorted.push_back(std::move(plan.items[i]));
    plan.items = std::move(sorted);

    QHash<QString, int> indexByKey;
    for (int i = 0; i < plan.items.size(); ++i) {
        SyncItem& item = plan.items[i];
        const QString key = foldKey(item.path, cs);
        indexByKey.insert(key, i);
        const qsizetype slash = key.lastIndexOf(u'/');
        if (slash >= 0) {
            item.parent = indexByKey.value(key.left(slash), -1);
            item.depth = item.parent >= 0 ? plan.items[item.parent].depth + 1 : 0;
        }
    }
    proposeSyncActions(plan);
    return plan;
}

void proposeSyncActions(SyncPlan& plan)
{
    for (SyncItem& item : plan.items) {
        item.proposed = propose(item, plan.options);
        item.action = item.proposed;
    }
}

bool isSyncActionValid(const SyncItem& item, SyncAction action)
{
    switch (action) {
    case SyncAction::None:
        return true;
    case SyncAction::CopyToRight:
        // Never over a folder that holds filtered-out items (it would have to be deleted).
        return item.hasLeft && !(item.leftIsDir() && item.rightIsDir()) &&
               !(item.rightIsDir() && item.excludedRight);
    case SyncAction::CopyToLeft:
        return item.hasRight && !(item.leftIsDir() && item.rightIsDir()) &&
               !(item.leftIsDir() && item.excludedLeft);
    case SyncAction::DeleteRight:
        return item.hasRight && !(item.rightIsDir() && item.excludedRight);
    case SyncAction::DeleteLeft:
        return item.hasLeft && !(item.leftIsDir() && item.excludedLeft);
    }
    return false;
}

qsizetype setSyncAction(SyncPlan& plan, qsizetype index, SyncAction action)
{
    plan.items[index].action = isSyncActionValid(plan.items[index], action) ? action : SyncAction::None;
    const qsizetype end = plan.subtreeEnd(index);
    for (qsizetype j = index + 1; j < end; ++j) {
        SyncItem& d = plan.items[j];
        d.action = isSyncActionValid(d, action) ? action : SyncAction::None;
    }
    return end;
}

qsizetype resetSyncAction(SyncPlan& plan, qsizetype index)
{
    const qsizetype end = plan.subtreeEnd(index);
    for (qsizetype j = index; j < end; ++j)
        plan.items[j].action = plan.items[j].proposed;
    return end;
}

SyncSummary summarizeSync(const SyncPlan& plan)
{
    SyncSummary s;
    for (const SyncItem& item : plan.items) {
        switch (item.action) {
        case SyncAction::CopyToRight:
            if (item.leftIsDir()) {
                ++s.createRightDirs;
            } else {
                ++s.copyRightFiles;
                s.copyRightBytes += qMax<qint64>(0, item.left.size);
            }
            break;
        case SyncAction::CopyToLeft:
            if (item.rightIsDir()) {
                ++s.createLeftDirs;
            } else {
                ++s.copyLeftFiles;
                s.copyLeftBytes += qMax<qint64>(0, item.right.size);
            }
            break;
        case SyncAction::DeleteRight:
            ++s.deleteRight;
            break;
        case SyncAction::DeleteLeft:
            ++s.deleteLeft;
            break;
        case SyncAction::None:
            if (item.isConflict())
                ++s.conflicts;
            else if (item.state == CompareState::Same)
                ++s.same;
            break;
        }
    }
    return s;
}

QList<TransferRequest> syncRequests(const SyncPlan& plan, const TransferOptions& base)
{
    QList<TransferRequest> out;
    if (auto r = requestFor(plan, true, base))
        out.push_back(std::move(*r));
    if (auto r = requestFor(plan, false, base))
        out.push_back(std::move(*r));
    return out;
}

QString syncDirectionName(SyncDirection direction)
{
    switch (direction) {
    case SyncDirection::LeftToRight:
        return QStringLiteral("left-to-right");
    case SyncDirection::RightToLeft:
        return QStringLiteral("right-to-left");
    case SyncDirection::Both:
        return QStringLiteral("both");
    }
    return {};
}

SyncDirection syncDirectionFromName(const QString& name)
{
    if (name == u"right-to-left")
        return SyncDirection::RightToLeft;
    if (name == u"both")
        return SyncDirection::Both;
    return SyncDirection::LeftToRight;
}

} // namespace s3fm
