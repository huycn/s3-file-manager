#pragma once

#include "core/Compare.h"
#include "core/Entry.h"
#include "core/Error.h"
#include "core/FolderSize.h"
#include "core/Location.h"
#include "core/Provider.h"

#include <QAbstractTableModel>
#include <QColor>
#include <QTimer>

#include <functional>
#include <memory>

class QFileSystemWatcher;

namespace s3fm {

class ProviderRegistry;
class OperationContext;

// Directory listing of one Location, loaded asynchronously from its Provider.
//
// * Navigation keeps the current rows until the new location's first page arrives;
//   on failure the model stays where it was and emits loadFailed().
// * Further pages are loaded automatically up to autoLoadLimit() entries, then on
//   demand through canFetchMore()/fetchMore().
// * refresh() reloads and applies the difference (rows keep their identity, so
//   selection and current item survive).
// * Row 0 is a synthetic ".." entry when the location has a parent.
// * Search results mode (showResults()): a virtual listing of entries from anywhere below
//   location(), filled with appendResults(). Names show the path relative to location(),
//   ".." leads to location() itself, refresh() does nothing. setLocation() leaves it.
// * Folder sizes (task 10.6): calculated on demand in the background and shown in the Size
//   column (running totals while counting). Dropped on navigation and clearFolderSizes().
class EntryListModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column
    {
        NameColumn,
        SizeColumn,
        ModifiedColumn,
        TypeColumn,
        StorageClassColumn,
        EtagColumn,
        VersionColumn, // versions / "as of" views
        CompareColumn, // panel comparison marks
        ColumnCount
    };
    enum Role
    {
        EntryRole = Qt::UserRole + 1,
        IsParentRole,
        IsDirectoryRole,
        IsHiddenRole,
        SortRole,
    };

    explicit EntryListModel(ProviderRegistry* registry, QObject* parent = nullptr);
    ~EntryListModel() override;

    Location location() const { return m_location; }
    // Location being loaded (equals location() when idle).
    Location pendingLocation() const { return m_pendingLocation; }
    void setLocation(const Location& location);
    void refresh();
    // Versions / "as of" listing (providers with Capability::Versions; ignored elsewhere).
    void setListOptions(const ListOptions& options);
    const ListOptions& listOptions() const { return m_options; }
    // True if the current location is listed with non-default options.
    bool showsVersions() const;
    void cancelLoading();
    bool isLoading() const { return m_loading; }

    // Search results (see class comment). showResults() clears the rows.
    void showResults(const Location& root);
    void appendResults(const EntryList& entries);
    // Drops result rows for which `remove` returns true.
    void removeResults(const std::function<bool(const Entry&)>& remove);
    bool isResults() const { return m_results; }
    // Path of a result row relative to location() (the name outside results mode).
    QString displayPath(int row) const;

    // Panel comparison marks, by row key (displayPath()). Cleared when the listing changes
    // (navigation, search results, a refresh that finds changes); compareMarksCleared() then.
    void setCompareMarks(QHash<QString, CompareMark> marks);
    void clearCompareMarks();
    bool hasCompareMarks() const { return !m_compareMarks.isEmpty(); }
    CompareMark compareMark(int row) const;
    // Text colour of a compare mark (invalid: default).
    static QColor compareColor(CompareState state);

    // Folder sizes, by folder location.
    struct FolderSizeState
    {
        enum class Status : quint8
        {
            None,
            Queued,
            Running,
            Done,
            Failed
        };
        Status status = Status::None;
        FolderSize size; // running totals while Running
        QString error;   // Failed
    };
    // Starts calculating the sizes of the folders (and buckets) at these source rows;
    // other rows and folders already counted or being counted are skipped. A few run at a
    // time, the rest wait. Returns how many were started or queued.
    int calculateFolderSizes(const QList<int>& rows);
    // Stops running and queued calculations (their rows go back to <DIR>).
    void cancelFolderSizes();
    // Cancels and forgets every folder size.
    void clearFolderSizes();
    bool isCalculatingFolderSizes() const { return !m_sizeRuns.isEmpty() || !m_sizeQueue.isEmpty(); }
    FolderSizeState folderSize(int row) const;
    // Size of the entry at `row` for totals: file size, or the counted folder size (-1 if not counted).
    qint64 effectiveSize(int row) const;
    qint64 effectiveSize(const Entry& entry) const;
    static constexpr int kMaxConcurrentFolderSizes = 4;

    bool hasParentRow() const { return m_hasParentRow; }
    bool isParentRow(int row) const { return m_hasParentRow && row == 0; }
    const Entry& entryAt(int row) const;
    int rowForName(const QString& name) const;
    int entryCount() const { return int(m_entries.size()); }
    const EntryList& entries() const { return m_entries; }

    int autoLoadLimit() const { return m_autoLoadLimit; }
    void setAutoLoadLimit(int limit) { m_autoLoadLimit = limit; }
    void setWatchLocalChanges(bool watch);

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool canFetchMore(const QModelIndex& parent) const override;
    void fetchMore(const QModelIndex& parent) override;

Q_SIGNALS:
    void loadingChanged(bool loading);
    void loadFailed(const s3fm::Location& location, const s3fm::Error& error);
    void locationChanged(const s3fm::Location& location);
    // All automatically loaded pages are in (more may be available via fetchMore).
    void loadFinished();
    void compareMarksCleared();
    // A folder size calculation started, finished, failed or was cancelled.
    void folderSizesChanged();

private:
    enum class LoadMode
    {
        Navigate,
        Append,
        Refresh
    };
    void requestPage(const Location& location, const QString& token, LoadMode mode);
    void handlePage(quint64 generation, LoadMode mode, const Location& location, Result<ListPage> result);
    void applyRefresh(EntryList fresh);
    // Removes the entries at these ascending indexes: row by row for a few runs of
    // adjacent rows, else in one layout change.
    void removeEntries(const QList<qsizetype>& indexes);
    static constexpr qsizetype kMaxRemoveSignals = 32;
    void setLoading(bool loading);
    void updateWatcher();
    int rowOffset() const { return m_hasParentRow ? 1 : 0; }
    QString typeName(const Entry& entry) const;
    struct SizeRun;
    void startQueuedFolderSizes();
    void finishFolderSize(const std::shared_ptr<SizeRun>& run, const Result<FolderSize>& result);
    void updateFolderSizeRows();
    void emitSizeChanged(const QString& key);

    ProviderRegistry* m_registry;
    ListOptions m_options;
    Location m_location;
    Location m_pendingLocation;
    EntryList m_entries;
    Entry m_parentEntry;
    bool m_hasParentRow = false;
    QString m_nextToken;
    bool m_loading = false;
    bool m_results = false;
    QStringList m_resultPaths; // results mode: per entry, relative to m_location
    quint64 m_generation = 0;
    std::shared_ptr<OperationContext> m_ctx;
    EntryList m_refreshBuffer;
    int m_autoLoadLimit = 200000; // ~140 MB of S3 entries (task 11.2 measurements)

    bool m_watchLocal = true;
    QFileSystemWatcher* m_watcher = nullptr;
    QTimer m_refreshDebounce;
    mutable QHash<QString, QString> m_typeNames;
    QHash<QString, CompareMark> m_compareMarks;

    QHash<QString, FolderSizeState> m_folderSizes; // by Location::toString()
    QHash<QString, std::shared_ptr<SizeRun>> m_sizeRuns;
    QList<Location> m_sizeQueue;
    QTimer m_sizeTimer; // refreshes running totals
};

} // namespace s3fm
