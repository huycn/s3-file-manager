#include "core/FolderSize.h"

#include "core/OperationContext.h"
#include "core/Search.h"

namespace s3fm {

Result<FolderSize> calculateFolderSize(Provider& provider, const Location& dir, OperationContext& ctx,
                                       const std::function<void(const FolderSize&)>& progress,
                                       int progressEvery)
{
    SearchCriteria everything;
    everything.includeHidden = true;
    everything.maxResults = 0;
    FolderSize total;
    qint64 sinceProgress = 0;
    const auto stats = runSearch(
        provider, dir, everything,
        [&](const Entry& e) {
            if (e.isDirectory()) {
                ++total.folders;
            } else {
                ++total.files;
                total.bytes += qMax<qint64>(0, e.size);
            }
            if (progress && ++sinceProgress >= progressEvery) {
                sinceProgress = 0;
                progress(total);
            }
        },
        ctx);
    if (!stats)
        return stats.error();
    if (ctx.isCancelled())
        return Error::cancelled();
    return total;
}

} // namespace s3fm
