#include "transfer/LocalExport.h"

#include "core/Format.h"
#include "core/OperationContext.h"
#include "core/Provider.h"

#include <QCoreApplication>
#include <QDir>

#include <optional>

namespace s3fm {

namespace {

struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::LocalExport)
};

struct FileTask
{
    Location location;
    QString versionId; // empty: current
    QString localPath;
    qint64 size = 0;
};

} // namespace

QString safeLocalName(const QString& name)
{
    QString out = name;
    for (QChar& c : out) {
        if (c == u'/' || c == u'\\' || c.unicode() < 0x20)
            c = u'_';
#ifdef Q_OS_WIN
        if (QStringView(u"<>:\"|?*").contains(c))
            c = u'_';
#endif
    }
    if (out.isEmpty() || out == u"." || out == u"..")
        out = QStringLiteral("_");
    return out;
}

Result<QStringList> exportToLocal(Provider& provider, const EntryList& items, const QString& dir,
                                  OperationContext& ctx, ExportProgress* progress, qint64 maxBytes)
{
    // 1. What to download (folders are listed first, so the total is known up front).
    QList<FileTask> files;
    QStringList folders; // local folders to create, parents first
    QStringList result;
    qint64 total = 0;
    auto tooLarge = [&]() -> std::optional<Error> {
        if (maxBytes < 0 || total <= maxBytes)
            return std::nullopt;
        return Error::make(ErrorCode::InvalidArgument,
                           Tr::tr("More than %1 to download; copy the items to a local folder instead")
                               .arg(formatSize(maxBytes)));
    };
    for (const Entry& item : items) {
        if (ctx.isCancelled())
            return Error::cancelled();
        if (item.isDeleteMarker)
            continue;
        const QString top = dir + u'/' + safeLocalName(item.name);
        if (!item.isDirectory()) {
            const bool olderVersion = !item.versionId.isEmpty() && !item.isLatest;
            files.push_back({item.location, olderVersion ? item.versionId : QString(), top, qMax<qint64>(0, item.size)});
            total += files.last().size;
            result.push_back(top);
            if (auto e = tooLarge())
                return *e;
            continue;
        }
        folders.push_back(top);
        result.push_back(top);
        std::optional<Error> limit;
        const VoidResult walked = provider.walk(
            item.location,
            [&](const Entry& e) {
                QStringList parts;
                for (const QString& part : item.location.relativePathTo(e.location).split(u'/', Qt::SkipEmptyParts))
                    parts.push_back(safeLocalName(part));
                if (parts.isEmpty())
                    return true;
                const QString local = top + u'/' + parts.join(u'/');
                if (e.isDirectory()) {
                    folders.push_back(local);
                    return true;
                }
                files.push_back({e.location, {}, local, qMax<qint64>(0, e.size)});
                total += files.last().size;
                limit = tooLarge();
                return !limit;
            },
            ctx);
        if (limit)
            return *limit;
        if (!walked)
            return walked.error();
    }
    if (progress) {
        progress->bytesTotal = total;
        progress->filesTotal = files.size();
    }

    // 2. Download.
    for (const QString& folder : std::as_const(folders)) {
        if (!QDir().mkpath(folder))
            return Error::make(ErrorCode::Io, Tr::tr("Cannot create %1").arg(QDir::toNativeSeparators(folder)));
    }
    qint64 finishedBytes = 0;
    for (const FileTask& task : std::as_const(files)) {
        if (ctx.isCancelled())
            return Error::cancelled();
        TransferParams params;
        params.sourceVersionId = task.versionId;
        OperationContext fileCtx([progress, finishedBytes](qint64 done, qint64) {
            if (progress)
                progress->bytesDone = finishedBytes + done;
        });
        fileCtx.setParent(&ctx);
        if (!task.versionId.isEmpty())
            fileCtx.setParams(&params);
        if (auto r = provider.download(task.location, task.localPath, fileCtx); !r)
            return r.error();
        finishedBytes += task.size;
        if (progress) {
            progress->bytesDone = finishedBytes;
            ++progress->filesDone;
        }
    }
    return result;
}

} // namespace s3fm
