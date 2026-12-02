#pragma once

#include "core/Error.h"
#include "core/Location.h"

#include <functional>

namespace s3fm {

class OperationContext;
class Provider;

// Total size of everything below a folder (task 10.6).
struct FolderSize
{
    qint64 bytes = 0;
    qint64 files = 0;
    qint64 folders = 0; // subfolders, at any depth
    bool operator==(const FolderSize&) const = default;
};

// Adds up the files below `dir`, recursively, hidden ones included. Blocking: run it on a
// worker (runIo). S3 lists the prefix flat (one request per 1000 keys); local folder
// symlinks are not followed and unreadable subfolders are skipped (as in runSearch()).
// `progress`, if set, is called on the worker with the running totals, at most every
// `progressEvery` entries. A missing `dir` gives an empty total; cancelling gives Cancelled.
Result<FolderSize> calculateFolderSize(Provider& provider, const Location& dir, OperationContext& ctx,
                                       const std::function<void(const FolderSize&)>& progress = {},
                                       int progressEvery = 100);

} // namespace s3fm
