#include "models/IconCache.h"

#include <QApplication>
#include <QMimeDatabase>
#include <QStyle>

#ifdef Q_OS_WIN
#include <QFileInfo>
#include <QImage>
#include <QPixmap>
#include <qt_windows.h>
// After windows.h:
#include <commctrl.h>
#include <commoncontrols.h>
#include <shellapi.h>
#endif

namespace s3fm {

#ifdef Q_OS_WIN
namespace {

// An icon from the shell's system image list, in the small, large and extra large sizes
// (16, 32 and 48 px at 100 %, scaled with the system DPI).
QIcon systemImageListIcon(int index)
{
    QIcon icon;
    for (int list : {SHIL_SMALL, SHIL_LARGE, SHIL_EXTRALARGE}) {
        IImageList* images = nullptr;
        if (FAILED(SHGetImageList(list, __uuidof(IImageList), reinterpret_cast<void**>(&images))) || !images)
            continue;
        HICON hicon = nullptr;
        if (SUCCEEDED(images->GetIcon(index, ILD_TRANSPARENT, &hicon)) && hicon) {
            const QImage image = QImage::fromHICON(hicon);
            if (!image.isNull())
                icon.addPixmap(QPixmap::fromImage(image));
            DestroyIcon(hicon);
        }
        images->Release();
    }
    return icon;
}

// A stock shell icon (folder, drive, ...): what Explorer shows.
QIcon stockIcon(SHSTOCKICONID id)
{
    SHSTOCKICONINFO info{};
    info.cbSize = sizeof(info);
    if (FAILED(SHGetStockIconInfo(id, SHGSI_SYSICONINDEX, &info)))
        return {};
    return systemImageListIcon(info.iSysImageIndex);
}

// The icon registered for a file-name extension. Asked by name only (SHGFI_USEFILEATTRIBUTES),
// so it works for S3 keys and never touches the disk.
QIcon extensionIcon(const QString& suffix)
{
    const std::wstring name = (QStringLiteral("file.") + suffix).toStdWString();
    SHFILEINFOW info{};
    if (!SHGetFileInfoW(name.c_str(), FILE_ATTRIBUTE_NORMAL, &info, sizeof(info),
                        SHGFI_SYSICONINDEX | SHGFI_USEFILEATTRIBUTES))
        return {};
    return systemImageListIcon(info.iIcon);
}

} // namespace
#endif

IconCache& IconCache::instance()
{
    static IconCache cache;
    return cache;
}

void IconCache::init()
{
    if (m_initialized)
        return;
    m_initialized = true;
    QStyle* style = QApplication::style();
    m_folder = QIcon::fromTheme(QStringLiteral("folder"), style->standardIcon(QStyle::SP_DirIcon));
    m_folderLink =
        QIcon::fromTheme(QStringLiteral("folder-link"), style->standardIcon(QStyle::SP_DirLinkIcon));
    m_file = QIcon::fromTheme(QStringLiteral("text-x-generic"), style->standardIcon(QStyle::SP_FileIcon));
    m_drive = QIcon::fromTheme(QStringLiteral("drive-harddisk"), style->standardIcon(QStyle::SP_DriveHDIcon));
    m_up = QIcon::fromTheme(QStringLiteral("go-up"), style->standardIcon(QStyle::SP_FileDialogToParent));
#ifdef Q_OS_WIN
    // Qt draws theme icons from the Segoe icon fonts on Windows, which lack some of them
    // (folders and files came out as empty boxes); the shell's own icons match Explorer.
    if (const QIcon folder = stockIcon(SIID_FOLDER); !folder.isNull())
        m_folder = m_folderLink = folder;
    if (const QIcon file = stockIcon(SIID_DOCNOASSOC); !file.isNull())
        m_file = file;
    if (const QIcon drive = stockIcon(SIID_DRIVEFIXED); !drive.isNull())
        m_drive = drive;
#endif
    m_bucket = QIcon(QStringLiteral(":/icons/bucket.svg"));
    m_connection = QIcon(QStringLiteral(":/icons/cloud.svg"));
}

QIcon IconCache::parentIcon()
{
    init();
    return m_up;
}

QIcon IconCache::mimeIcon(const QString& fileName)
{
#ifdef Q_OS_WIN
    const QString suffix = QFileInfo(fileName).suffix().toLower();
    if (suffix.isEmpty())
        return m_file;
    const QString key = u'.' + suffix;
    if (auto it = m_byMime.constFind(key); it != m_byMime.cend())
        return it.value();
    QIcon icon = extensionIcon(suffix);
    if (icon.isNull())
        icon = m_file;
    m_byMime.insert(key, icon);
    return icon;
#else
    static const QMimeDatabase db;
    const QMimeType mime = db.mimeTypeForFile(fileName, QMimeDatabase::MatchExtension);
    const QString key = mime.name();
    if (auto it = m_byMime.constFind(key); it != m_byMime.cend())
        return it.value();
    QIcon icon = QIcon::fromTheme(mime.iconName());
    if (icon.isNull())
        icon = QIcon::fromTheme(mime.genericIconName());
    if (icon.isNull())
        icon = m_file;
    m_byMime.insert(key, icon);
    return icon;
#endif
}

QIcon IconCache::iconFor(const Entry& entry)
{
    init();
    switch (entry.type) {
    case Entry::Type::Bucket:
        return m_bucket;
    case Entry::Type::Connection:
        return m_connection;
    case Entry::Type::Directory:
        if (entry.location.isLocal() && entry.location.isDirectoryLike())
            return m_drive;
        return entry.isSymlink ? m_folderLink : m_folder;
    case Entry::Type::File:
        return mimeIcon(entry.name);
    }
    return m_file;
}

} // namespace s3fm
