#pragma once

#include <QLockFile>
#include <QString>
#include <QTemporaryDir>

#include <chrono>
#include <memory>

namespace s3fm {

// Files that hold object contents outside the folders the user chose (temporary copies
// for viewing and editing, drag exports, transfer staging) are kept from other users of
// the machine. On Unix folders get 0700 and files 0600; on Windows the per-user ACLs of
// %TEMP% and %LOCALAPPDATA% already do this, so these functions only create the folder.

// Prefixes of the temporary folders (followed by six random characters).
inline constexpr QStringView kEditTempPrefix = u"s3fm-edit-";
inline constexpr QStringView kDragTempPrefix = u"s3fm-drag-";
inline constexpr QStringView kStagingTempPrefix = u"s3fm-staging-";

// Creates `path` (with its parents) and limits it to the owner, also when it already
// existed. False if it cannot be created.
bool ensurePrivateDir(const QString& path);

// Read and write for the owner only. False if the permissions cannot be set.
bool restrictToOwner(const QString& file);

// A new folder with a unique name below `root` (QTemporaryDir: 0700), removed with
// everything in it on destruction. It holds a lock file for its lifetime, so that
// removeStaleTempDirs() of a later run can tell when the program that made it is gone.
class PrivateTempDir
{
public:
    explicit PrivateTempDir(QStringView prefix, const QString& root = {});
    ~PrivateTempDir();
    PrivateTempDir(const PrivateTempDir&) = delete;
    PrivateTempDir& operator=(const PrivateTempDir&) = delete;

    bool isValid() const { return m_dir.isValid(); }
    QString path() const { return m_dir.path(); }
    QString errorString() const { return m_dir.errorString(); }

    static QString lockFileName();

private:
    QTemporaryDir m_dir;
    std::unique_ptr<QLockFile> m_lock; // released before the folder is removed
};

// Removes the folders below `root` that a PrivateTempDir with `prefix` left behind (the
// program crashed or was killed): their lock file is stale and nothing in them changed
// for `keep` (a folder holding nothing but its lock file is removed at once). A folder
// whose lock file is gone must also be an hour old. Folders of
// running instances and other users' folders are left alone. Returns the number removed.
int removeStaleTempDirs(const QString& root, QStringView prefix, std::chrono::seconds keep);

} // namespace s3fm
