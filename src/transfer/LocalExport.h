#pragma once

#include "core/Entry.h"
#include "core/Error.h"

#include <QStringList>

#include <atomic>

namespace s3fm {

class OperationContext;
class Provider;

// Progress of exportToLocal(), readable from another thread.
struct ExportProgress
{
    std::atomic<qint64> bytesDone{0};
    std::atomic<qint64> bytesTotal{-1}; // known once the folders are listed
    std::atomic<qint64> filesDone{0};
    std::atomic<qint64> filesTotal{-1};
};

// Downloads `items` (files, and folders with everything below them) from `provider` into the
// existing local folder `dir`, for handing them to other applications (task 10.7: dragging
// S3 objects to the desktop). Returns the local paths of the items, in their order.
//
// * Names are made safe for the local disk: path separators and "."/".." become "_", so no
//   key can write outside `dir`; empty key segments ("a//b") are dropped.
// * Older versions (versions view) are downloaded as that version; delete markers are skipped.
// * Fails with InvalidArgument, before downloading anything, when the files add up to more
//   than `maxBytes` (< 0: no limit). Cancelling gives Cancelled; files already downloaded stay.
Result<QStringList> exportToLocal(Provider& provider, const EntryList& items, const QString& dir,
                                  OperationContext& ctx, ExportProgress* progress = nullptr,
                                  qint64 maxBytes = -1);

// `name` as a single safe file name (see exportToLocal()).
QString safeLocalName(const QString& name);

} // namespace s3fm
