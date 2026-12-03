#include "core/PrivateFiles.h"

#include "core/Logging.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

#include <algorithm>
#include <optional>

#ifdef Q_OS_UNIX
#include <unistd.h>
#endif

namespace s3fm {

namespace {

constexpr QFileDevice::Permissions kOwnerDir = QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                               QFileDevice::ExeOwner | QFileDevice::ReadUser |
                                               QFileDevice::WriteUser | QFileDevice::ExeUser;
constexpr QFileDevice::Permissions kOwnerFile =
    QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadUser | QFileDevice::WriteUser;

bool ownedByMe([[maybe_unused]] const QFileInfo& info)
{
#ifdef Q_OS_UNIX
    return info.ownerId() == ::getuid();
#else
    return true; // %TEMP% is per user
#endif
}

// Latest modification below `dir` (the folder itself included); symbolic links are not followed.
QDateTime lastChange(const QString& dir)
{
    QDateTime latest = QFileInfo(dir).lastModified();
    QDirIterator it(dir, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo info = it.nextFileInfo();
        if (info.lastModified() > latest)
            latest = info.lastModified();
    }
    return latest;
}

// True if `dir` holds a file other than the lock file (empty subfolders do not count).
bool holdsFiles(const QString& dir, const QString& lockFile)
{
    QDirIterator it(dir, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        if (it.nextFileInfo().absoluteFilePath() != lockFile)
            return true;
    }
    return false;
}

} // namespace

bool ensurePrivateDir(const QString& path)
{
    if (!QDir().mkpath(path))
        return false;
#ifdef Q_OS_UNIX
    if (!QFile::setPermissions(path, kOwnerDir)) {
        qCWarning(lcCore) << "cannot restrict permissions of" << path;
        return false;
    }
#endif
    return true;
}

bool restrictToOwner([[maybe_unused]] const QString& file)
{
#ifdef Q_OS_UNIX
    return QFile::setPermissions(file, kOwnerFile);
#else
    return true;
#endif
}

PrivateTempDir::PrivateTempDir(QStringView prefix, const QString& root)
    : m_dir((root.isEmpty() ? QDir::tempPath() : root) + u'/' + prefix.toString() + QStringLiteral("XXXXXX"))
{
    if (!m_dir.isValid())
        return;
    m_lock = std::make_unique<QLockFile>(m_dir.filePath(lockFileName()));
    m_lock->setStaleLockTime(0); // stale only when its process is gone, never by age
    if (!m_lock->tryLock(0))
        qCWarning(lcCore) << "cannot lock temporary folder" << m_dir.path();
}

PrivateTempDir::~PrivateTempDir() = default;

QString PrivateTempDir::lockFileName()
{
    return QStringLiteral(".s3fm.lock");
}

int removeStaleTempDirs(const QString& root, QStringView prefix, std::chrono::seconds keep)
{
    int removed = 0;
    const QFileInfoList candidates = QDir(root).entryInfoList({prefix.toString() + QStringLiteral("??????")},
                                                              QDir::Dirs | QDir::NoSymLinks | QDir::Hidden);
    for (const QFileInfo& dir : candidates) {
        if (!ownedByMe(dir))
            continue;
        // Without a lock file (released by an earlier sweep that kept the folder, or not
        // taken yet by an instance that is starting) the folder must be at least an hour old.
        // Nothing in it but the lock means nothing to lose (no file was opened for editing).
        const QString lockPath = dir.absoluteFilePath() + u'/' + PrivateTempDir::lockFileName();
        const bool hasFiles = holdsFiles(dir.absoluteFilePath(), QFileInfo(lockPath).absoluteFilePath());
        std::optional<QLockFile> lock;
        std::chrono::seconds minAge = std::chrono::hours(1);
        if (hasFiles)
            minAge = std::max<std::chrono::seconds>(minAge, keep);
        if (QFileInfo::exists(lockPath)) {
            lock.emplace(lockPath);
            lock->setStaleLockTime(0);
            if (!lock->tryLock(0))
                continue; // the program that made it still runs
            minAge = hasFiles ? keep : std::chrono::seconds(0);
        }
        if (minAge.count() > 0 &&
            lastChange(dir.absoluteFilePath()) > QDateTime::currentDateTimeUtc().addSecs(-minAge.count())) {
            qCInfo(lcCore) << "keeping files of an earlier session in" << dir.absoluteFilePath();
            continue;
        }
        lock.reset(); // Windows cannot delete a lock file that is still open
        if (QDir(dir.absoluteFilePath()).removeRecursively()) {
            ++removed;
            qCInfo(lcCore) << "removed temporary files left by an earlier session:" << dir.absoluteFilePath();
        } else {
            qCWarning(lcCore) << "cannot remove" << dir.absoluteFilePath();
        }
    }
    return removed;
}

} // namespace s3fm
