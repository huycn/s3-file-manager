#pragma once

#include "core/Compare.h"
#include "core/Entry.h"
#include "core/Search.h"
#include "transfer/TransferTypes.h"
#include "ui/HeaderColors.h"
#include "ui/Shortcuts.h"

#include <QHash>
#include <QList>
#include <QMainWindow>
#include <QPointer>

#include <optional>

class QMenu;
class QMessageBox;
class QPushButton;
class QSplitter;
class QStyle;

namespace s3fm {

class CommandPalette;
class ConnectionStore;
class PanelTabs;
class PanelWidget;
class PlacesStore;
class RemoteFiles;
class ProviderRegistry;
class TransferDock;
class LogBuffer;
class LogDock;
class QuickViewDock;
class TransferJob;
struct SyncPlan;
class TransferQueue;
class UpdateChecker;
struct Error;
namespace updates {
struct Release;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // Without a `transfers` queue the window creates its own (not persisted).
    explicit MainWindow(ProviderRegistry* registry, ConnectionStore* connections = nullptr,
                        TransferQueue* transfers = nullptr, QWidget* parent = nullptr);
    ~MainWindow() override;

    // The panel shown on each side (the current tab).
    PanelWidget* leftPanel() const { return m_left; }
    PanelWidget* rightPanel() const { return m_right; }
    PanelWidget* activePanel() const { return m_active; }
    PanelWidget* otherPanel() const { return m_active == m_left ? m_right : m_left; }
    void setActivePanel(PanelWidget* panel);
    // Tabs of each side (task 10.5), and every panel of both sides.
    PanelTabs* leftTabs() const { return m_leftTabs; }
    PanelTabs* rightTabs() const { return m_rightTabs; }
    PanelTabs* tabsOf(const PanelWidget* panel) const;
    QList<PanelWidget*> allPanels() const;
    // Bookmarks and recent locations (saved in the settings as they change).
    PlacesStore* places() const { return m_places; }

    // Shortcuts (task 10.8): the built-in ones, the ones in use, and changing them (saved
    // as overrides of the defaults).
    const ShortcutMap& defaultShortcuts() const { return m_defaultShortcuts; }
    ShortcutMap currentShortcuts() const;
    void setShortcuts(const ShortcutMap& shortcuts);
    // The menu an action is in (without '&'), for the palette and the shortcuts dialog.
    QString menuOf(const QString& actionName) const { return m_actionMenus.value(actionName); }
    // Command-line locations (task 10.9): opens `left`/`right` (invalid: keep the restored
    // one) in the current tabs or, with `newTab`, in new tabs; the side of the first one becomes
    // active. A file or S3 object opens its folder with it selected; emits startupLocationsOpened()
    // once every location was handed to its panel.
    void openStartupLocations(const Location& left, const Location& right, bool newTab);
    // Opens the command palette (Ctrl+Shift+P).
    void showCommandPalette();
    CommandPalette* commandPalette() const { return m_palette; }

    QAction* action(const QString& name) const { return m_actions.value(name); }
    // Automatic update checks: shortly after start, then whenever one is due (weekly), while
    // enabled in Settings. Called by main(); windows in tests never check on their own. Null
    // in builds without S3FM_UPDATE_CHECK.
    void startUpdateChecks();
    UpdateChecker* updateChecker() const { return m_updates; }
    RemoteFiles* remoteFiles() const { return m_remote; }
    TransferQueue* transferQueue() const { return m_transfers; }
    TransferDock* transferDock() const { return m_transferDock; }
    QuickViewDock* quickViewDock() const { return m_quickView; }

    // Queues a copy/move/delete job and shows the transfer dock. Exposed for tests.
    TransferJob* startTransfer(const TransferRequest& request);
    // Loads interrupted transfers from the queue's store; returns how many.
    int restoreTransfers();

    // Parses the text of a copy/move target prompt. Relative text is resolved against
    // `base`; a trailing separator marks a directory.
    // Compares the two panels with `options` (no dialog); emits compareFinished() when the
    // marks are shown or the comparison was given up. Exposed for tests.
    void comparePanelsWith(const CompareOptions& options);

    // Why the panels cannot be synchronized (empty: they can).
    QString syncRefusal() const;
    // Queues the jobs that carry out a synchronization plan. Exposed for tests.
    QList<TransferJob*> queueSync(const SyncPlan& plan);

    static Location resolveTarget(const QString& text, const Location& base, bool* isDirectory);

Q_SIGNALS:
    void transferFinished(s3fm::TransferJob* job);
    void compareFinished();
    void startupLocationsOpened();

protected:
    void closeEvent(QCloseEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void changeEvent(QEvent* event) override;
    void childEvent(QChildEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void createActions();
    void createMenus();
    QWidget* createFunctionKeyBar();
    void updateFunctionKeyBar();
    // Enables the actions that apply to the active panel's location, current row and selection.
    void updateActionStates();
    void applyShortcuts(const ShortcutMap& shortcuts);
    // Paints everything but the file and transfer lists (menu bar, address rows, status lines,
    // function-key bar, Transfers dock frame and toolbar, status bar) in the title bar's colours.
    void applyHeaderColors();
    void applyHeaderPalette(QWidget* widget) const;
    QAction* addAction(const QString& name, const QString& text, const QList<QKeySequence>& shortcuts,
                       void (MainWindow::*slot)());
    void buildPlacesMenu(QMenu* menu, PanelWidget* panel);
    // Creates and wires a panel for a new tab.
    PanelWidget* createPanel(QWidget* parent);
    void onTabChanged(PanelTabs* tabs, PanelWidget* current, PanelWidget* previous);
    // The current panel of the side `panel` is not on.
    PanelWidget* otherSide(const PanelWidget* panel) const;
    void newTab();
    void closeTab();
    void nextTab();
    void nextPane();
    void previousPane();
    // Moves keyboard focus `step` panes on: the active panel, then each shown dock.
    void focusPane(int step);
    void previousTab();
    void openInNewTab();
    void addBookmark();
    void manageBookmarks();
    void showRecentLocations();
    void populateBookmarksMenu(QMenu* menu);
    // Bookmarks and recent locations as menu entries that open in `panel`.
    void addBookmarkActions(QMenu* menu, PanelWidget* panel, bool numbered);
    void addRecentActions(QMenu* menu, PanelWidget* panel);
    QString placeLabel(const Location& location) const;
    void savePlaces() const;
    void restoreWindowState();
    void saveWindowState() const;

    void copyOrMove(bool move);
    // The Copy/Move dialog for `items` from `sourceDir`, proposing `targetDir`.
    void copyOrMoveItems(const EntryList& items, const Location& sourceDir, const Location& targetDir, bool move);
    void copySelection() { copyOrMove(false); }
    void moveSelection() { copyOrMove(true); }
    void renameCurrent();
    void makeDirectory();
    void deleteSelection();
    void viewCurrent();
    void editCurrent();
    void openEntry(const Entry& entry);
    void refreshActive();
    void toggleHidden();
    void toggleFunctionKeyBar();
    void setFunctionKeyBarVisible(bool visible);
    void calculateFolderSizes();
    void swapPanels();
    void selectAll();
    void deselectAll();
    void invertSelection();
    void goBack();
    void goForward();
    void goHome();
    void goRoot();
    void editAddress();
    void quickFilter();
    void findFiles();
    void comparePanels();
    void synchronizeFolders();
    void goToContainingFolder();
    // After a delete/move job: drops the results it removed from search result panels.
    void pruneSearchResults(const TransferJob* job);
    void leftPlaces();
    void rightPlaces();
    void copyLocation();
    void targetToOther();
    void showShortcuts();
    void showAbout();
    void checkForUpdates();
    void updateChecked(const updates::Release& latest, bool automatic);
    void updateCheckFailed(const Error& error, bool automatic);
    void manageConnections();
    void showProperties();
    void editObjects();
    void shareLink();
    void toggleVersions();
    void browseAsOf();
    void versionHistory();
    void restoreArchive();
    void incompleteUploads();
    void createBucket();
    void bucketProperties();
    void deleteBucket(const Entry& bucket);
    // Refreshes panels showing the connection's bucket list; panels inside a deleted
    // bucket go back to the list.
    void bucketListChanged(const QString& connectionId, const QString& removedBucket = {});
    void deleteVersions(const EntryList& versions);
    // Message and false if `items` (from a versions view) cannot be copied/moved/renamed.
    bool checkVersionSelection(const EntryList& items, bool move);
    void showContextMenu(PanelWidget* panel, const QPoint& globalPos);
    void copyS3Uri();
    void copyObjectUrl();
    void copyArn();
    void copyLines(const QStringList& lines);
    void populateConnectionsMenu(QMenu* menu);
    void quit() { close(); }
    void onTransferFinished(TransferJob* job);
    void onConflictRequested(TransferJob* job, const ConflictInfo& info);
    void showNextConflict();
    void transferSettings(); // the settings dialog on its Transfers page
    void showSettings();
    void openSettings(int page);
    void pauseAllTransfers();
    void resumeAllTransfers();
    void clearFinishedTransfers();

    ProviderRegistry* m_registry;
    ConnectionStore* m_connections;
    RemoteFiles* m_remote;
    TransferQueue* m_transfers;
    QuickViewDock* m_quickView = nullptr;
    LogDock* m_logDock = nullptr;
    TransferDock* m_transferDock = nullptr;
    UpdateChecker* m_updates = nullptr;
    QPointer<QMessageBox> m_updateBox;
    QList<QPair<QPointer<TransferJob>, ConflictInfo>> m_pendingConflicts;
    bool m_conflictOpen = false;
    TransferOptions m_lastOptions;
    std::optional<SearchCriteria> m_lastSearch;
    std::optional<HeaderColors> m_headerColors;
    QWidget* m_functionKeyBar = nullptr;
    QStyle* m_menuBarStyle = nullptr;
    QSplitter* m_splitter;
    PlacesStore* m_places;
    PanelTabs* m_leftTabs = nullptr;
    PanelTabs* m_rightTabs = nullptr;
    PanelWidget* m_left = nullptr;
    PanelWidget* m_right = nullptr;
    PanelWidget* m_active = nullptr;
    QHash<QString, QAction*> m_actions;
    QList<QAction*> m_actionOrder;
    ShortcutMap m_defaultShortcuts;
    QHash<QString, QString> m_actionMenus;
    QList<QPair<QPushButton*, QString>> m_functionKeys;
    CommandPalette* m_palette = nullptr;
    QStringList m_paletteRecent;
};

} // namespace s3fm
