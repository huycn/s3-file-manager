// Private temporary files and their cleanup after a crash (task 11.3).

#include "core/PrivateFiles.h"
#include "transfer/TransferStore.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

#include <chrono>
#include <filesystem>

using namespace s3fm;
using namespace std::chrono_literals;

namespace {

void writeFile(const QString& path, const QByteArray& data = "x")
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

// Moves the modification time of `path` and everything below it into the past.
void age(const QString& path, std::chrono::hours by)
{
    const auto when = std::filesystem::file_time_type::clock::now() - by;
    const std::filesystem::path root(path.toStdU16String());
    for (const auto& entry : std::filesystem::recursive_directory_iterator(root))
        std::filesystem::last_write_time(entry.path(), when);
    std::filesystem::last_write_time(root, when);
}

#ifdef Q_OS_UNIX
constexpr QFileDevice::Permissions kGroupOrOther = QFileDevice::ReadGroup | QFileDevice::WriteGroup |
                                                   QFileDevice::ExeGroup | QFileDevice::ReadOther |
                                                   QFileDevice::WriteOther | QFileDevice::ExeOther;
#endif

} // namespace

class TestPrivateFiles : public QObject
{
    Q_OBJECT

    // A PrivateTempDir made by a process that exited without cleaning up.
    QString crashedDir(QStringView prefix, const QString& root)
    {
        QProcess helper;
#ifdef Q_OS_WIN
        const QString exe = QStringLiteral("/privatefiles_helper.exe");
#else
        const QString exe = QStringLiteral("/privatefiles_helper");
#endif
        helper.start(QCoreApplication::applicationDirPath() + exe, {prefix.toString(), root});
        if (!helper.waitForFinished(10000) || helper.exitCode() != 0)
            return {};
        return QString::fromLocal8Bit(helper.readAllStandardOutput());
    }

private Q_SLOTS:
    void privateDirAndFile()
    {
        QTemporaryDir tmp;
        const QString dir = tmp.filePath(QStringLiteral("a/b"));
        QVERIFY(ensurePrivateDir(dir));
        QVERIFY(QFileInfo(dir).isDir());
        const QString file = dir + QStringLiteral("/f");
        writeFile(file);
        QVERIFY(restrictToOwner(file));
#ifdef Q_OS_UNIX
        QCOMPARE(QFileInfo(dir).permissions() & kGroupOrOther, QFileDevice::Permissions());
        QCOMPARE(QFileInfo(file).permissions() & kGroupOrOther, QFileDevice::Permissions());
        QVERIFY(QFileInfo(file).permissions().testFlag(QFileDevice::WriteOwner));
        // An existing folder is restricted too (folders made by earlier versions).
        const QString open = tmp.filePath(QStringLiteral("open"));
        QVERIFY(QDir().mkdir(open));
        QVERIFY(QFile::setPermissions(open, QFileInfo(open).permissions() | QFileDevice::ReadOther |
                                                QFileDevice::ExeOther));
        QVERIFY(ensurePrivateDir(open));
        QCOMPARE(QFileInfo(open).permissions() & kGroupOrOther, QFileDevice::Permissions());
#endif
    }

    void tempDirLifetime()
    {
        QTemporaryDir root;
        QString path;
        {
            const PrivateTempDir dir(kEditTempPrefix, root.path());
            QVERIFY(dir.isValid());
            path = dir.path();
            QVERIFY(QFileInfo(path).fileName().startsWith(kEditTempPrefix));
            QVERIFY(QFileInfo::exists(path + u'/' + PrivateTempDir::lockFileName()));
#ifdef Q_OS_UNIX
            QCOMPARE(QFileInfo(path).permissions() & kGroupOrOther, QFileDevice::Permissions());
#endif
            // A running instance's folder is never removed, however old.
            writeFile(path + QStringLiteral("/f"));
            age(path, 24h * 30);
            QCOMPARE(removeStaleTempDirs(root.path(), kEditTempPrefix, 0s), 0);
            QVERIFY(QFileInfo::exists(path + QStringLiteral("/f")));
        }
        QVERIFY(!QFileInfo::exists(path));
    }

    void staleDirsRemoved()
    {
        QTemporaryDir root;
        const QString drag = crashedDir(kDragTempPrefix, root.path());
        QVERIFY(!drag.isEmpty());
        QVERIFY(QFileInfo::exists(drag + u'/' + PrivateTempDir::lockFileName()));
        writeFile(drag + QStringLiteral("/exported.bin"));
        // Other prefixes and other folders are not touched.
        QCOMPARE(removeStaleTempDirs(root.path(), kEditTempPrefix, 0s), 0);
        QVERIFY(QFileInfo::exists(drag));
        QCOMPARE(removeStaleTempDirs(root.path(), kDragTempPrefix, 0s), 1);
        QVERIFY(!QFileInfo::exists(drag));
    }

    void emptyDirsRemovedAtOnce()
    {
        QTemporaryDir root;
        // A crashed instance that never opened a file for editing: nothing to keep.
        const QString edit = crashedDir(kEditTempPrefix, root.path());
        QVERIFY(!edit.isEmpty());
        QVERIFY(QDir(edit).mkdir(QStringLiteral("empty")));
        QCOMPARE(removeStaleTempDirs(root.path(), kEditTempPrefix, 24h * 7), 1);
        QVERIFY(!QFileInfo::exists(edit));
        // Without its lock file, an empty folder needs only the hour, not the week.
        const QString unlocked = root.filePath(kEditTempPrefix.toString() + QStringLiteral("abcdef"));
        QVERIFY(QDir().mkdir(unlocked));
        age(unlocked, 2h);
        QCOMPARE(removeStaleTempDirs(root.path(), kEditTempPrefix, 24h * 7), 1);
    }

    void recentEditsKept()
    {
        QTemporaryDir root;
        const QString edit = crashedDir(kEditTempPrefix, root.path());
        QVERIFY(!edit.isEmpty());
        writeFile(edit + QStringLiteral("/changed.txt"));
        // Changed within the week: may hold edits that were never uploaded.
        QCOMPARE(removeStaleTempDirs(root.path(), kEditTempPrefix, 24h * 7), 0);
        QVERIFY(QFileInfo::exists(edit + QStringLiteral("/changed.txt")));
        // The lock file went with the check; the folder is still removed once it is old enough.
        age(edit, 24h * 8);
        QCOMPARE(removeStaleTempDirs(root.path(), kEditTempPrefix, 24h * 7), 1);
        QVERIFY(!QFileInfo::exists(edit));
    }

    void dirsWithoutLock()
    {
        QTemporaryDir root;
        // An instance that has made its folder but not locked it yet: left alone for an hour.
        const QString starting = root.filePath(kDragTempPrefix.toString() + QStringLiteral("abcdef"));
        QVERIFY(QDir().mkdir(starting));
        QCOMPARE(removeStaleTempDirs(root.path(), kDragTempPrefix, 0s), 0);
        age(starting, 2h);
        QCOMPARE(removeStaleTempDirs(root.path(), kDragTempPrefix, 0s), 1);
        // Names that do not match the pattern, and files, are ignored.
        const QString other = root.filePath(kDragTempPrefix.toString() + QStringLiteral("toolong"));
        QVERIFY(QDir().mkdir(other));
        writeFile(root.filePath(kDragTempPrefix.toString() + QStringLiteral("file00")));
        age(root.path(), 2h);
        QCOMPARE(removeStaleTempDirs(root.path(), kDragTempPrefix, 0s), 0);
        QVERIFY(QFileInfo::exists(other));
    }

#ifdef Q_OS_UNIX
    void symlinksNotFollowed()
    {
        QTemporaryDir root;
        QTemporaryDir target;
        writeFile(target.filePath(QStringLiteral("keep")));
        QVERIFY(QFile::link(target.path(), root.filePath(kDragTempPrefix.toString() + QStringLiteral("linked"))));
        age(target.path(), 2h);
        QCOMPARE(removeStaleTempDirs(root.path(), kDragTempPrefix, 0s), 0);
        QVERIFY(QFileInfo::exists(target.filePath(QStringLiteral("keep"))));
    }
#endif

    void transferStore()
    {
        QTemporaryDir tmp;
        const QString root = tmp.filePath(QStringLiteral("transfers"));
        const TransferStore store(root);
#ifdef Q_OS_UNIX
        QCOMPARE(QFileInfo(root).permissions() & kGroupOrOther, QFileDevice::Permissions());
#endif
        QVERIFY(store.stagingDir().startsWith(root + u'/'));
        QVERIFY(QDir().mkpath(store.stagingDir()));
        const QString live = store.stagingDir() + QStringLiteral("/20261202-101010-000-abcdef-0.tmp");
        const QString livePart =
            store.stagingDir() + QStringLiteral("/20261202-101010-000-abcdef-1.tmp.s3fm-part");
        const QString orphan = store.stagingDir() + QStringLiteral("/20261201-090000-000-123456-0.tmp");
        writeFile(live);
        writeFile(livePart);
        writeFile(orphan);
        QCOMPARE(store.removeStagingExcept({QStringLiteral("20261202-101010-000-abcdef")}), 1);
        QVERIFY(QFileInfo::exists(live));
        QVERIFY(QFileInfo::exists(livePart));
        QVERIFY(!QFileInfo::exists(orphan));
        QCOMPARE(store.removeStagingExcept({}), 2);
    }
};

QTEST_GUILESS_MAIN(TestPrivateFiles)
#include "tst_privatefiles.moc"
