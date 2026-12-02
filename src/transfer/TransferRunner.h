#pragma once

// Internal: executes one TransferJob on a worker thread.

#include "transfer/TransferJob.h"
#include "transfer/TransferMath.h"

#include <QElapsedTimer>
#include <QHash>
#include <QSet>

#include <atomic>
#include <memory>

namespace s3fm {

class Provider;

class JobRunner
{
public:
    JobRunner(std::shared_ptr<detail::JobCore> core, TransferJob* job);
    void run();

    // Releases partial state (incomplete multipart uploads, partial and staging
    // files) of the job's unfinished tasks. Blocking; call on a worker thread.
    static void discardPartials(const std::shared_ptr<detail::JobCore>& core);
    static QString stagingFile(const detail::JobCore& core, int index);

private:
    enum class Decision
    {
        Overwrite,
        Skip,
        Rename,
        Cancel
    };

    bool cancelled() const { return m_master->isCancelled(); }
    void jobFail(const Location& item, const Error& error);
    void publish(bool force = false);
    void setStage(TransferProgress::Stage stage, const QString& item = {});

    Decision resolveConflict(const Entry& source, const Entry& existing);
    Location uniqueTarget(const Location& target, OperationContext& ctx);

    bool plan(QList<TransferTask>& tasks);
    bool planSync(QList<TransferTask>& tasks);
    bool expandSource(int top, const Entry& source, const Location& target, QList<TransferTask>& tasks);
    void initCounters();
    void executeDirectories();
    void executeFiles();
    void workerLoop();
    void processFile(int index);
    VoidResult transferFile(int index, const TransferTask& task, const Location& target,
                            OperationContext& ctx);
    void ensureParent(const Location& target, OperationContext& ctx);
    // False if the destination folder listing shows that `target` does not exist (so no
    // HEAD is needed before writing it); true if it may exist or the folder was not listed.
    bool mayExist(const Location& target, OperationContext& ctx);
    void markTask(int index, TaskState state, const Error& error = {});
    void finishMove();
    void runDelete();

    std::shared_ptr<detail::JobCore> m_core;
    detail::JobCore& c;
    TransferJob* m_job;
    std::shared_ptr<OperationContext> m_master;
    TransferSettings m_settings;
    const TransferRequest& m_req;
    transfer::PathFilter m_filter;
    std::shared_ptr<Provider> m_src;
    std::shared_ptr<Provider> m_dst;

    bool m_implicitDirs = false;
    QSet<Location> m_nonEmptyDirs;
    QMutex m_dirsMutex;
    QSet<Location> m_ensuredDirs;

    // Names in destination folders that receive several files (implicit-directory
    // destinations only), listed once by the first worker that needs them instead of one
    // HEAD per file. Created before the workers start; each guarded by its own mutex.
    struct FolderListing
    {
        QMutex mutex;
        bool listed = false;
        bool complete = false; // false: failed or too large, ask per file
        qsizetype maxEntries = 0;
        QSet<QString> names;
    };
    QHash<Location, std::shared_ptr<FolderListing>> m_folderListings;
    // A folder is listed when at least this many files go into it; the listing is given up
    // after kListingEntriesPerFile entries per such file (one listing request returns up to
    // 1,000 names, so it stays far cheaper than the HEADs it replaces).
    static constexpr int kMinFilesForListing = 4;
    static constexpr int kListingEntriesPerFile = 200;

    QList<int> m_fileOrder;
    std::atomic<int> m_cursor{0};

    QMutex m_progressMutex; // guards the progress fields below
    TransferProgress m_progress;
    qint64 m_doneBytes = 0;
    QHash<int, qint64> m_inflight;
    QHash<int, QString> m_inflightNames;
    QElapsedTimer m_publishTimer;
    QElapsedTimer m_clock;
    qint64 m_sampleMs = 0;
    qint64 m_sampleBytes = 0;
    int m_renamed = 0;
};

} // namespace s3fm
