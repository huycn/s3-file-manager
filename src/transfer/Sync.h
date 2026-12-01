#pragma once

#include "core/Compare.h"
#include "core/Entry.h"
#include "core/Error.h"
#include "transfer/TransferTypes.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace s3fm {

class OperationContext;
class Provider;

// Folder synchronization (task 10.3): planSync() walks two folders and pairs their contents by
// relative path; every item gets a proposed action that the preview can change; syncRequests()
// turns the actions into transfer jobs.

enum class SyncDirection : quint8
{
    LeftToRight,
    RightToLeft,
    Both,
};

struct SyncOptions
{
    SyncDirection direction = SyncDirection::LeftToRight;
    // Times (with tolerance) and same-size content checks, as in Compare Panels.
    // `compare.includeDirectories` is ignored: folders are always part of a sync.
    CompareOptions compare;
    // One-way only: delete what exists in the destination but not in the source, and replace
    // a folder by a file (or the other way round). Two-way syncs never delete: without a record
    // of the last sync, "deleted here" cannot be told from "new there".
    bool deleteExtraneous = false;
    // Wildcard patterns (transfer::PathFilter) applied to both sides. Items left out are
    // neither copied nor deleted, and a folder holding any of them is never deleted as a whole.
    QStringList include;
    QStringList exclude;

    bool isOneWay() const { return direction != SyncDirection::Both; }
    bool operator==(const SyncOptions&) const = default;
};

enum class SyncAction : quint8
{
    None, // nothing to do (identical, skipped, or a conflict left alone)
    CopyToRight,
    CopyToLeft,
    DeleteRight,
    DeleteLeft,
};

struct SyncItem
{
    QString path; // relative to the roots, '/'-separated, no trailing '/'
    Entry left;   // valid when hasLeft
    Entry right;  // valid when hasRight
    bool hasLeft = false;
    bool hasRight = false;
    // Folders: something below was left out by the filters on that side.
    bool excludedLeft = false;
    bool excludedRight = false;
    int parent = -1; // index of the enclosing folder's item, -1 at the top level
    int depth = 0;
    // Comparison from the left side's point of view (Unique: only on the side that has it).
    CompareState state = CompareState::None;
    ContentVerdict content = ContentVerdict::NotChecked;
    QString note;
    SyncAction proposed = SyncAction::None;
    SyncAction action = SyncAction::None;

    QString name() const { return path.mid(path.lastIndexOf(u'/') + 1); }
    bool leftIsDir() const { return hasLeft && left.isDirectory(); }
    bool rightIsDir() const { return hasRight && right.isDirectory(); }
    bool isDirectory() const { return leftIsDir() || rightIsDir(); }
    // Both sides have it and the plan cannot tell which one wins: different files without
    // usable times (two-way), or a file on one side and a folder on the other.
    bool isConflict() const
    {
        return state == CompareState::Conflict ||
               (state == CompareState::Different && proposed == SyncAction::None);
    }
    // The file sizes differ, or a content check found a difference.
    bool contentDiffers() const;
    // Short, translated description of how the two sides relate ("left newer", "only right", …).
    QString stateText() const;
};

struct SyncPlan
{
    Location leftRoot;
    Location rightRoot;
    SyncOptions options;
    QList<SyncItem> items; // pre-order: a folder comes right before its contents
    int unverified = 0;    // file pairs whose content could not be checked
    int errors = 0;        // content checks that failed (see the items' notes)

    // End (exclusive) of the contents of item `index`: its subtree is [index + 1, end).
    qsizetype subtreeEnd(qsizetype index) const;
};

struct SyncSummary
{
    int copyRightFiles = 0;
    qint64 copyRightBytes = 0;
    int copyLeftFiles = 0;
    qint64 copyLeftBytes = 0;
    int createRightDirs = 0;
    int createLeftDirs = 0;
    int deleteRight = 0; // items (files and folders)
    int deleteLeft = 0;
    int conflicts = 0; // conflicts left alone
    int same = 0;      // identical files

    bool hasWork() const
    {
        return copyRightFiles + copyLeftFiles + createRightDirs + createLeftDirs + deleteRight + deleteLeft >
               0;
    }
    // "3 files (2.1 MB) to the right, 1 to delete on the right, 2 conflicts" (translated).
    QString toString() const;
};

// Walks both folders and pairs what is in them. Blocking. Progress: (items scanned, -1) while
// walking, then (content checks done, checks needed). Fails when a walk fails or on cancel.
Result<SyncPlan> planSync(Provider& left, const Location& leftRoot, Provider& right,
                          const Location& rightRoot, const SyncOptions& options,
                          const ContentComparer& content, OperationContext& ctx);

// Proposes an action for every item from plan.options (direction, deleteExtraneous) and resets
// the current actions to it. planSync() already did this; call it again after changing options.
void proposeSyncActions(SyncPlan& plan);

// Whether `action` makes sense for the item (None always does).
bool isSyncActionValid(const SyncItem& item, SyncAction action);

// Sets item `index` to `action` (must be valid) and its contents to the same action where
// valid, None elsewhere. Returns the end of the changed range [index, end).
qsizetype setSyncAction(SyncPlan& plan, qsizetype index, SyncAction action);
// Puts item `index` and its contents back to their proposed actions. Returns the range end.
qsizetype resetSyncAction(SyncPlan& plan, qsizetype index);

SyncSummary summarizeSync(const SyncPlan& plan);

// Transfer requests (TransferKind::Sync) that carry out the plan's current actions: one per
// direction with anything to do. `base` supplies the transfer options (verify, storage class,
// encryption…); conflicts are always overwritten since the plan has decided.
QList<TransferRequest> syncRequests(const SyncPlan& plan, const TransferOptions& base = {});

QString syncDirectionName(SyncDirection direction); // "left-to-right", … (settings)
SyncDirection syncDirectionFromName(const QString& name);

} // namespace s3fm
