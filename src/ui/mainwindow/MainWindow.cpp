#include "ui/mainwindow/MainWindow.h"

#include "connections/AddressResolver.h"
#include "connections/ConnectionStore.h"
#include "connections/S3Urls.h"
#include "connections/UpdateCheck.h"
#include "core/Async.h"
#include "core/Logging.h"
#include "core/OperationContext.h"
#include "core/Places.h"
#include "core/Provider.h"
#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "providers/ContentCompare.h"
#include "providers/s3/S3BucketService.h"
#include "providers/s3/S3ObjectService.h"
#include "providers/s3/S3Provider.h"
#include "providers/s3/S3VersionService.h"
#include "transfer/Sync.h"
#include "transfer/TransferJob.h"
#include "transfer/TransferQueue.h"
#include "ui/CommandPalette.h"
#include "ui/ErrorMessage.h"
#include "ui/HeaderColors.h"
#include "ui/I18n.h"
#include "ui/RemoteFiles.h"
#include "ui/Theme.h"
#include "ui/dialogs/BookmarksDialog.h"
#include "ui/dialogs/BucketPropertiesDialog.h"
#include "ui/dialogs/CompareDialog.h"
#include "ui/dialogs/ConflictDialog.h"
#include "ui/dialogs/ConnectionDialog.h"
#include "ui/dialogs/CreateBucketDialog.h"
#include "ui/dialogs/DeleteBucketDialog.h"
#include "ui/dialogs/MultipartUploadsDialog.h"
#include "ui/dialogs/ObjectEditDialog.h"
#include "ui/dialogs/PresignDialog.h"
#include "ui/dialogs/PropertiesDialog.h"
#include "ui/dialogs/RestoreArchiveDialog.h"
#include "ui/dialogs/SearchDialog.h"
#include "ui/dialogs/SettingsDialog.h"
#include "ui/dialogs/ShortcutsDialog.h"
#include "ui/dialogs/SyncDialog.h"
#include "ui/dialogs/TargetDialog.h"
#include "ui/dialogs/VersionHistoryDialog.h"
#include "ui/dialogs/ViewerDialog.h"
#include "ui/docks/LogDock.h"
#include "ui/docks/QuickViewDock.h"
#include "ui/docks/TransferDock.h"
#include "ui/panel/PanelTabs.h"
#include "ui/panel/PanelView.h"
#include "ui/panel/PanelWidget.h"
#include "ui/widgets/BlankSplitter.h"

#include <QApplication>
#include <QChildEvent>
#include <QClipboard>
#include <QCloseEvent>
#include <QDateTimeEdit>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QProgressDialog>
#include <QProxyStyle>
#include <QPushButton>
#include <QSettings>
#include <QSplitter>
#include <QStatusBar>
#include <QStorageInfo>
#include <QStyleOption>
#include <QTimer>
#include <QTreeView>
#include <QUrl>
#include <QVBoxLayout>

#include <utility>

namespace s3fm {

namespace {

// Paints the menu bar background with its own palette (the header colours, which follow
// window activation). Breeze would otherwise fill it from the colour scheme in the active
// colour even when the window is inactive.
class MenuBarStyle : public QProxyStyle
{
public:
    using QProxyStyle::QProxyStyle;

    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget) const override
    {
        if (element == CE_MenuBarEmptyArea || element == CE_MenuBarItem)
            painter->fillRect(option->rect, option->palette.window());
        if (element == CE_MenuBarEmptyArea)
            return;
        QProxyStyle::drawControl(element, option, painter, widget);
    }
};

} // namespace

MainWindow::MainWindow(ProviderRegistry* registry, ConnectionStore* connections, TransferQueue* transfers,
                       QWidget* parent)
    : QMainWindow(parent), m_registry(registry), m_connections(connections),
      m_remote(new RemoteFiles(registry, this)),
      m_transfers(transfers ? transfers : new TransferQueue(registry, this))
{
    setWindowTitle(tr("S3 File Manager"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    resize(1200, 760);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(4, 4, 4, 0);
    layout->setSpacing(4);

    m_places = new PlacesStore(this);
    {
        QSettings settings;
        settings.beginGroup(QStringLiteral("places"));
        m_places->load(settings);
    }
    connect(m_places, &PlacesStore::bookmarksChanged, this, &MainWindow::savePlaces);
    connect(m_places, &PlacesStore::recentChanged, this, &MainWindow::savePlaces);

    m_splitter = new BlankSplitter(Qt::Horizontal, central);
    m_splitter->setChildrenCollapsible(false);
    const PanelTabs::Factory factory = [this](QWidget* stack) { return createPanel(stack); };
    m_leftTabs = new PanelTabs(factory, m_splitter);
    m_rightTabs = new PanelTabs(factory, m_splitter);
    m_leftTabs->setObjectName(QStringLiteral("leftTabs"));
    m_rightTabs->setObjectName(QStringLiteral("rightTabs"));
    m_splitter->addWidget(m_leftTabs);
    m_splitter->addWidget(m_rightTabs);
    layout->addWidget(m_splitter, 1);
    setCentralWidget(central);
    for (PanelTabs* tabs : {m_leftTabs, m_rightTabs}) {
        connect(tabs, &PanelTabs::currentChanged, this,
                [this, tabs](PanelWidget* current, PanelWidget* previous) {
                    onTabChanged(tabs, current, previous);
                });
        connect(tabs, &PanelTabs::countChanged, this, &MainWindow::updateActionStates);
        connect(tabs, &PanelTabs::tabBarActivated, this, [this, tabs] {
            setActivePanel(tabs->current());
            tabs->current()->focusView();
        });
        tabs->addTab();
    }

    m_quickView = new QuickViewDock(m_registry, this);
    addDockWidget(Qt::RightDockWidgetArea, m_quickView);
    m_quickView->hide();

    // The application log (main() installs one; tests and embedders get an empty one).
    LogBuffer* log = LogBuffer::installed();
    if (!log)
        log = new LogBuffer(LogBuffer::DefaultCapacity, this);
    m_logDock = new LogDock(log, this);
    addDockWidget(Qt::BottomDockWidgetArea, m_logDock);
    m_logDock->hide();

    m_transferDock = new TransferDock(m_transfers, this);
    addDockWidget(Qt::BottomDockWidgetArea, m_transferDock);
    m_transferDock->hide();
    connect(m_transferDock, &TransferDock::settingsRequested, this, &MainWindow::transferSettings);
    connect(m_transfers, &TransferQueue::jobFinished, this, &MainWindow::onTransferFinished);
    connect(m_transfers, &TransferQueue::conflictRequested, this, &MainWindow::onConflictRequested);

    createActions();
    createMenus();
    m_functionKeyBar = createFunctionKeyBar();
    layout->addWidget(m_functionKeyBar);
    setFunctionKeyBarVisible(false); // View > Function Key Bar; restoreWindowState() applies the saved choice
    {
        QSettings settings;
        applyShortcuts(resolveShortcuts(m_defaultShortcuts, loadShortcutOverrides(settings)));
        m_paletteRecent = settings.value(QStringLiteral("commandPalette/recent")).toStringList();
    }
    applyHeaderColors();

    // Always shown (the window does not jump when a message comes or goes), with the same vertical
    // spacing as the panel status lines and without the separator line some styles draw on top.
    QStatusBar* bar = statusBar();
    bar->setContentsMargins(0, 3, 0, 3);
    bar->setSizeGripEnabled(false);
    bar->setStyleSheet(QStringLiteral("QStatusBar { border: none; }"));

    connect(m_remote, &RemoteFiles::uploaded, this, [this](const Location& location) {
        statusBar()->showMessage(tr("Uploaded %1").arg(location.displayString()), 4000);
        const QList<PanelWidget*> panels = allPanels();
        for (PanelWidget* p : panels) {
            if (p->location() == location.parent())
                p->refreshWhenShown();
        }
    });

    setActivePanel(m_left);
    restoreWindowState();
    // Mouse back/forward buttons: application-wide, so they work over any child of a panel
    // (list, header, address bar), including widgets created later.
    qApp->installEventFilter(this);
    m_active->focusView();
}

MainWindow::~MainWindow() = default;

// ---------------------------------------------------------------------------
// Actions, menus, function-key bar
// ---------------------------------------------------------------------------

QAction* MainWindow::addAction(const QString& name, const QString& text, const QList<QKeySequence>& shortcuts,
                               void (MainWindow::*slot)())
{
    auto* a = new QAction(text, this);
    a->setObjectName(name);
    a->setShortcuts(shortcuts);
    a->setShortcutContext(Qt::WindowShortcut);
    connect(a, &QAction::triggered, this, slot);
    QMainWindow::addAction(a);
    m_actions.insert(name, a);
    m_actionOrder.push_back(a);
    m_defaultShortcuts.insert(name, shortcuts);
    return a;
}

void MainWindow::createActions()
{
    using K = QKeySequence;
    addAction(QStringLiteral("view"), tr("&View", "action: view the current file (F3)"), {K(Qt::Key_F3)},
              &MainWindow::viewCurrent);
    addAction(QStringLiteral("edit"), tr("&Edit"), {K(Qt::Key_F4)}, &MainWindow::editCurrent);
    addAction(QStringLiteral("copy"), tr("&Copy…"), {K(Qt::Key_F5)}, &MainWindow::copySelection);
    addAction(QStringLiteral("move"), tr("&Move…"), {K(Qt::Key_F6)}, &MainWindow::moveSelection);
    addAction(QStringLiteral("rename"), tr("&Rename…"), {K(Qt::SHIFT | Qt::Key_F6), K(Qt::Key_F2)},
              &MainWindow::renameCurrent);
    addAction(QStringLiteral("mkdir"), tr("New &Folder…"), {K(Qt::Key_F7)}, &MainWindow::makeDirectory);
    addAction(QStringLiteral("delete"), tr("&Delete…"), {K(Qt::Key_F8), K(Qt::Key_Delete)},
              &MainWindow::deleteSelection);
    addAction(QStringLiteral("settings"), tr("Settin&gs…"), {K(Qt::CTRL | Qt::Key_Comma)},
              &MainWindow::showSettings);
    addAction(QStringLiteral("quit"), tr("&Quit"), {K(Qt::Key_F10), K(Qt::CTRL | Qt::Key_Q)},
              &MainWindow::quit);
    addAction(QStringLiteral("copyLocation"), tr("Copy &Location"), {K(Qt::CTRL | Qt::SHIFT | Qt::Key_C)},
              &MainWindow::copyLocation);
    addAction(QStringLiteral("copyS3Uri"), tr("Copy S3 &URI"), {}, &MainWindow::copyS3Uri);
    addAction(QStringLiteral("copyUrl"), tr("Copy &HTTP URL"), {}, &MainWindow::copyObjectUrl);
    addAction(QStringLiteral("copyArn"), tr("Copy &ARN"), {}, &MainWindow::copyArn);
    addAction(QStringLiteral("properties"), tr("&Properties"),
              {K(Qt::ALT | Qt::Key_Return), K(Qt::ALT | Qt::Key_Enter)}, &MainWindow::showProperties);
    addAction(QStringLiteral("editObjects"), tr("Edit Metadata, &Tags, Storage…"), {K(Qt::CTRL | Qt::Key_E)},
              &MainWindow::editObjects);
    addAction(QStringLiteral("shareLink"), tr("&Share Link (Presigned URL)…"),
              {K(Qt::CTRL | Qt::SHIFT | Qt::Key_L)}, &MainWindow::shareLink);
    QAction* versions = addAction(QStringLiteral("showVersions"), tr("Show &Versions"),
                                  {K(Qt::CTRL | Qt::SHIFT | Qt::Key_V)}, &MainWindow::toggleVersions);
    versions->setCheckable(true);
    addAction(QStringLiteral("browseAsOf"), tr("Browse &As Of…"), {K(Qt::CTRL | Qt::SHIFT | Qt::Key_T)},
              &MainWindow::browseAsOf);
    addAction(QStringLiteral("versionHistory"), tr("Version &History…"),
              {K(Qt::CTRL | Qt::SHIFT | Qt::Key_H)}, &MainWindow::versionHistory);
    addAction(QStringLiteral("restoreArchive"), tr("&Restore from Archive…"), {},
              &MainWindow::restoreArchive);
    addAction(QStringLiteral("incompleteUploads"), tr("&Incomplete Multipart Uploads…"), {},
              &MainWindow::incompleteUploads);
    addAction(QStringLiteral("newBucket"), tr("New &Bucket…"), {K(Qt::CTRL | Qt::SHIFT | Qt::Key_N)},
              &MainWindow::createBucket);
    addAction(QStringLiteral("bucketProperties"), tr("B&ucket Properties…"),
              {K(Qt::CTRL | Qt::SHIFT | Qt::Key_B)}, &MainWindow::bucketProperties);

    addAction(QStringLiteral("selectAll"), tr("Select &All"), {K(Qt::CTRL | Qt::Key_A)},
              &MainWindow::selectAll);
    addAction(QStringLiteral("deselectAll"), tr("&Deselect All"), {K(Qt::CTRL | Qt::SHIFT | Qt::Key_A)},
              &MainWindow::deselectAll);
    addAction(QStringLiteral("invertSelection"), tr("&Invert Selection"), {K(Qt::CTRL | Qt::Key_I)},
              &MainWindow::invertSelection);
    addAction(QStringLiteral("quickFilter"), tr("Quick &Filter…"), {K(Qt::CTRL | Qt::Key_F)},
              &MainWindow::quickFilter);
    addAction(QStringLiteral("findFiles"), tr("F&ind Files…"),
              {K(Qt::ALT | Qt::Key_F7), K(Qt::CTRL | Qt::SHIFT | Qt::Key_F)}, &MainWindow::findFiles);
    addAction(QStringLiteral("comparePanels"), tr("&Compare Panels…"), {K(Qt::SHIFT | Qt::Key_F2)},
              &MainWindow::comparePanels);
    addAction(QStringLiteral("synchronize"), tr("S&ynchronize Folders…"),
              {K(Qt::CTRL | Qt::SHIFT | Qt::Key_S)}, &MainWindow::synchronizeFolders);
    addAction(QStringLiteral("containingFolder"), tr("Go to &Containing Folder"), {K(Qt::CTRL | Qt::Key_G)},
              &MainWindow::goToContainingFolder);

    addAction(QStringLiteral("refresh"), tr("&Refresh"), {K(Qt::CTRL | Qt::Key_R)},
              &MainWindow::refreshActive);
    addAction(QStringLiteral("folderSizes"), tr("Calculate Folder Si&zes"),
              {K(Qt::ALT | Qt::SHIFT | Qt::Key_Return), K(Qt::ALT | Qt::SHIFT | Qt::Key_Enter)},
              &MainWindow::calculateFolderSizes);
    QAction* hidden = addAction(QStringLiteral("showHidden"), tr("Show &Hidden Files"),
                                {K(Qt::CTRL | Qt::Key_H)}, &MainWindow::toggleHidden);
    hidden->setCheckable(true);
    QAction* keyBar = addAction(QStringLiteral("showFunctionKeyBar"), tr("Function &Key Bar"), {},
                                &MainWindow::toggleFunctionKeyBar);
    keyBar->setCheckable(true);
    addAction(QStringLiteral("swapPanels"), tr("&Swap Panels"), {K(Qt::CTRL | Qt::Key_U)},
              &MainWindow::swapPanels);
    addAction(QStringLiteral("targetToOther"), tr("Open in &Other Panel"), {K(Qt::CTRL | Qt::Key_Right)},
              &MainWindow::targetToOther);
    addAction(QStringLiteral("newTab"), tr("New &Tab"), {K(Qt::CTRL | Qt::Key_T)}, &MainWindow::newTab);
    addAction(QStringLiteral("openInNewTab"), tr("Open in New Ta&b"), {K(Qt::CTRL | Qt::Key_Up)},
              &MainWindow::openInNewTab);
    addAction(QStringLiteral("closeTab"), tr("&Close Tab"), {K(Qt::CTRL | Qt::Key_W)}, &MainWindow::closeTab);
    addAction(QStringLiteral("nextTab"), tr("Ne&xt Tab"), {K(Qt::CTRL | Qt::Key_Tab)}, &MainWindow::nextTab);
    addAction(QStringLiteral("previousTab"), tr("Pre&vious Tab"), {K(Qt::CTRL | Qt::SHIFT | Qt::Key_Tab)},
              &MainWindow::previousTab);

    // Tab stays in the panels (it switches between them), so the docks need their own keys (task 11.4).
    addAction(QStringLiteral("nextPane"), tr("Next Pa&ne"), {K(Qt::CTRL | Qt::Key_F6)},
              &MainWindow::nextPane);
    addAction(QStringLiteral("previousPane"), tr("Previous Pan&e"), {K(Qt::CTRL | Qt::SHIFT | Qt::Key_F6)},
              &MainWindow::previousPane);

    addAction(QStringLiteral("back"), tr("&Back"), {K(Qt::ALT | Qt::Key_Left)}, &MainWindow::goBack);
    addAction(QStringLiteral("forward"), tr("&Forward"), {K(Qt::ALT | Qt::Key_Right)},
              &MainWindow::goForward);
    addAction(QStringLiteral("home"), tr("&Home"), {K(Qt::ALT | Qt::Key_Home)}, &MainWindow::goHome);
    addAction(QStringLiteral("root"), tr("&Root"), {K(Qt::CTRL | Qt::Key_Backslash)}, &MainWindow::goRoot);
    addAction(QStringLiteral("address"), tr("Edit &Address"), {K(Qt::CTRL | Qt::Key_L)},
              &MainWindow::editAddress);
    addAction(QStringLiteral("leftPlaces"), tr("&Left Panel Places…"), {K(Qt::ALT | Qt::Key_F1)},
              &MainWindow::leftPlaces);
    addAction(QStringLiteral("rightPlaces"), tr("R&ight Panel Places…"), {K(Qt::ALT | Qt::Key_F2)},
              &MainWindow::rightPlaces);
    addAction(QStringLiteral("recentLocations"), tr("Rece&nt Locations…"), {K(Qt::ALT | Qt::Key_Down)},
              &MainWindow::showRecentLocations);
    addAction(QStringLiteral("addBookmark"), tr("&Add Bookmark…"), {K(Qt::CTRL | Qt::Key_D)},
              &MainWindow::addBookmark);
    addAction(QStringLiteral("manageBookmarks"), tr("&Manage Bookmarks…"), {K(Qt::CTRL | Qt::SHIFT | Qt::Key_D)},
              &MainWindow::manageBookmarks);

    addAction(QStringLiteral("connections"), tr("&Manage Connections…"), {K(Qt::CTRL | Qt::Key_K)},
              &MainWindow::manageConnections);

    QAction* dockToggle = m_transferDock->toggleViewAction();
    dockToggle->setObjectName(QStringLiteral("showTransfers"));
    dockToggle->setText(tr("Show &Transfers"));
    dockToggle->setShortcut(K(Qt::CTRL | Qt::Key_J));
    QMainWindow::addAction(dockToggle);
    m_actions.insert(QStringLiteral("showTransfers"), dockToggle);
    m_actionOrder.push_back(dockToggle);
    m_defaultShortcuts.insert(QStringLiteral("showTransfers"), dockToggle->shortcuts());
    QAction* quickView = m_quickView->toggleViewAction();
    quickView->setObjectName(QStringLiteral("quickView"));
    quickView->setText(tr("&Quick View"));
    quickView->setShortcut(K(Qt::CTRL | Qt::SHIFT | Qt::Key_Q));
    QMainWindow::addAction(quickView);
    m_actions.insert(QStringLiteral("quickView"), quickView);
    m_actionOrder.push_back(quickView);
    m_defaultShortcuts.insert(QStringLiteral("quickView"), quickView->shortcuts());
    QAction* showLog = m_logDock->toggleViewAction();
    showLog->setObjectName(QStringLiteral("showLog"));
    showLog->setText(tr("&Log"));
    showLog->setShortcut(K(Qt::CTRL | Qt::ALT | Qt::Key_L));
    QMainWindow::addAction(showLog);
    m_actions.insert(QStringLiteral("showLog"), showLog);
    m_actionOrder.push_back(showLog);
    m_defaultShortcuts.insert(QStringLiteral("showLog"), showLog->shortcuts());
    addAction(QStringLiteral("pauseAllTransfers"), tr("&Pause All"), {}, &MainWindow::pauseAllTransfers);
    addAction(QStringLiteral("resumeAllTransfers"), tr("&Resume All"), {}, &MainWindow::resumeAllTransfers);
    addAction(QStringLiteral("clearFinishedTransfers"), tr("&Clear Finished"), {},
              &MainWindow::clearFinishedTransfers);
    addAction(QStringLiteral("transferSettings"), tr("Transfer &Settings…"), {},
              &MainWindow::transferSettings);
    // The dock already tracks whether anything can be paused, resumed or cleared, live from the
    // queue; the menu entries follow its toolbar buttons.
    for (const auto& [mine, dock] : {std::pair{"pauseAllTransfers", "pauseAll"},
                                     std::pair{"resumeAllTransfers", "resumeAll"},
                                     std::pair{"clearFinishedTransfers", "clearFinished"}}) {
        QAction* menuAction = m_actions.value(QLatin1String(mine));
        QAction* dockAction = m_transferDock->action(QLatin1String(dock));
        menuAction->setEnabled(dockAction->isEnabled());
        connect(dockAction, &QAction::changed, menuAction,
                [menuAction, dockAction] { menuAction->setEnabled(dockAction->isEnabled()); });
    }

    addAction(QStringLiteral("commandPalette"), tr("Command &Palette…"), {K(Qt::CTRL | Qt::SHIFT | Qt::Key_P)},
              &MainWindow::showCommandPalette);
    addAction(QStringLiteral("shortcuts"), tr("&Keyboard Shortcuts…"), {K(Qt::Key_F1)},
              &MainWindow::showShortcuts);
    if (updates::kAvailable) {
        m_updates = new UpdateChecker(this);
        connect(m_updates, &UpdateChecker::checked, this, &MainWindow::updateChecked);
        connect(m_updates, &UpdateChecker::failed, this, &MainWindow::updateCheckFailed);
        addAction(QStringLiteral("checkForUpdates"), tr("Check for &Updates…"), {}, &MainWindow::checkForUpdates);
    }
    addAction(QStringLiteral("about"), tr("&About"), {}, &MainWindow::showAbout);
}

void MainWindow::createMenus()
{
    auto add = [this](QMenu* menu, const QStringList& names) {
        connect(menu, &QMenu::aboutToShow, this, &MainWindow::updateActionStates);
        for (const QString& n : names) {
            if (n.isEmpty())
                menu->addSeparator();
            else
                menu->addAction(m_actions.value(n));
        }
    };
    add(menuBar()->addMenu(tr("&File")),
        {QStringLiteral("view"),         QStringLiteral("edit"),       {},
         QStringLiteral("copy"),         QStringLiteral("move"),       QStringLiteral("rename"),
         QStringLiteral("mkdir"),        QStringLiteral("delete"),     QStringLiteral("findFiles"),
         QStringLiteral("synchronize"),  {},                           QStringLiteral("copyLocation"),
         QStringLiteral("copyS3Uri"),    QStringLiteral("copyUrl"),    QStringLiteral("copyArn"),
         QStringLiteral("shareLink"),    {},                           QStringLiteral("editObjects"),
         QStringLiteral("properties"),   {},                           QStringLiteral("settings"),
         QStringLiteral("quit")});
    add(menuBar()->addMenu(tr("&Select")), {QStringLiteral("selectAll"),
                                            QStringLiteral("deselectAll"),
                                            QStringLiteral("invertSelection"),
                                            {},
                                            QStringLiteral("quickFilter"),
                                            QStringLiteral("comparePanels")});
    add(menuBar()->addMenu(tr("&View", "menu")), {QStringLiteral("commandPalette"),
                                                  {},
                                                  QStringLiteral("refresh"),
                                                  QStringLiteral("showHidden"),
                                                  QStringLiteral("quickView"),
                                                  QStringLiteral("showLog"),
                                                  QStringLiteral("showFunctionKeyBar"),
                                                  QStringLiteral("folderSizes"),
                                                  {},
                                                  QStringLiteral("swapPanels"),
                                                  QStringLiteral("targetToOther"),
                                                  {},
                                                  QStringLiteral("newTab"),
                                                  QStringLiteral("openInNewTab"),
                                                  QStringLiteral("closeTab"),
                                                  QStringLiteral("nextTab"),
                                                  QStringLiteral("previousTab"),
                                                  {},
                                                  QStringLiteral("nextPane"),
                                                  QStringLiteral("previousPane")});
    add(menuBar()->addMenu(tr("&Go")), {QStringLiteral("back"),
                                        QStringLiteral("forward"),
                                        QStringLiteral("home"),
                                        QStringLiteral("root"),
                                        QStringLiteral("containingFolder"),
                                        {},
                                        QStringLiteral("address"),
                                        QStringLiteral("leftPlaces"),
                                        QStringLiteral("rightPlaces"),
                                        QStringLiteral("recentLocations")});
    QMenu* bookmarksMenu = menuBar()->addMenu(tr("&Bookmarks"));
    connect(bookmarksMenu, &QMenu::aboutToShow, this,
            [this, bookmarksMenu] { populateBookmarksMenu(bookmarksMenu); });
    populateBookmarksMenu(bookmarksMenu);
    add(menuBar()->addMenu(tr("&Transfers")), {QStringLiteral("showTransfers"),
                                               {},
                                               QStringLiteral("pauseAllTransfers"),
                                               QStringLiteral("resumeAllTransfers"),
                                               QStringLiteral("clearFinishedTransfers"),
                                               {},
                                               QStringLiteral("transferSettings")});
    add(menuBar()->addMenu(tr("S&3")), {QStringLiteral("editObjects"),
                                        QStringLiteral("shareLink"),
                                        {},
                                        QStringLiteral("showVersions"),
                                        QStringLiteral("browseAsOf"),
                                        QStringLiteral("versionHistory"),
                                        {},
                                        QStringLiteral("restoreArchive"),
                                        QStringLiteral("incompleteUploads"),
                                        {},
                                        QStringLiteral("newBucket"),
                                        QStringLiteral("bucketProperties")});
    QMenu* connectionsMenu = menuBar()->addMenu(tr("&Connections"));
    connect(connectionsMenu, &QMenu::aboutToShow, this,
            [this, connectionsMenu] { populateConnectionsMenu(connectionsMenu); });
    populateConnectionsMenu(connectionsMenu);
    QStringList help = {QStringLiteral("shortcuts"), {}};
    if (m_updates)
        help.push_back(QStringLiteral("checkForUpdates"));
    help.push_back(QStringLiteral("about"));
    add(menuBar()->addMenu(tr("&Help")), help);

    // Where each action lives, for the command palette and the shortcuts dialog (the first
    // menu wins: some actions are in two).
    const auto menus = menuBar()->actions();
    for (const QAction* menuAction : menus) {
        const QMenu* menu = menuAction->menu();
        if (!menu)
            continue;
        QString title = menu->title();
        title.remove(u'&');
        const auto items = menu->actions();
        for (const QAction* a : items) {
            if (!a->objectName().isEmpty() && !m_actionMenus.contains(a->objectName()))
                m_actionMenus.insert(a->objectName(), title);
        }
    }
}

QWidget* MainWindow::createFunctionKeyBar()
{
    auto* bar = new QWidget(this);
    bar->setObjectName(QStringLiteral("functionKeyBar"));
    auto* layout = new QHBoxLayout(bar);
    layout->setContentsMargins(0, 0, 0, 4);
    layout->setSpacing(2);
    const QList<QPair<QString, QString>> keys = {
        {QStringLiteral("F3"), QStringLiteral("view")},  {QStringLiteral("F4"), QStringLiteral("edit")},
        {QStringLiteral("F5"), QStringLiteral("copy")},  {QStringLiteral("F6"), QStringLiteral("move")},
        {QStringLiteral("F7"), QStringLiteral("mkdir")}, {QStringLiteral("F8"), QStringLiteral("delete")},
        {QStringLiteral("F10"), QStringLiteral("quit")},
    };
    for (const auto& [key, name] : keys) {
        QAction* a = m_actions.value(name);
        auto* button = new QPushButton(bar);
        button->setFocusPolicy(Qt::NoFocus);
        button->setFlat(true);
        connect(button, &QPushButton::clicked, a, &QAction::trigger);
        button->setEnabled(a->isEnabled());
        connect(a, &QAction::changed, button, [button, a] { button->setEnabled(a->isEnabled()); });
        layout->addWidget(button, 1);
        m_functionKeys.push_back({button, name});
    }
    updateFunctionKeyBar();
    return bar;
}

void MainWindow::updateFunctionKeyBar()
{
    for (const auto& [button, name] : std::as_const(m_functionKeys)) {
        const QAction* a = m_actions.value(name);
        QString label = a->text();
        label.remove(u'&');
        label.remove(QStringLiteral("…"));
        // The function key if the command has one (the bar is about F-keys), else its first key.
        const QList<QKeySequence> shortcuts = a->shortcuts();
        QKeySequence key = shortcuts.value(0);
        for (const QKeySequence& k : shortcuts) {
            const Qt::Key code = k[0].key();
            if (k.count() == 1 && code >= Qt::Key_F1 && code <= Qt::Key_F35 &&
                k[0].keyboardModifiers() == Qt::NoModifier) {
                key = k;
                break;
            }
        }
        button->setText(key.isEmpty() ? label
                                      : QStringLiteral("%1 %2").arg(key.toString(QKeySequence::NativeText), label));
    }
}

void MainWindow::updateActionStates()
{
    PanelWidget* panel = m_active;
    if (!panel || m_actions.isEmpty())
        return; // still constructing
    const Location here = panel->location();
    const std::optional<Entry> current = panel->currentEntry();
    const bool targets = panel->hasTargets();
    const bool search = panel->isSearchResults();
    const bool atConnection = here.isS3Connection(); // the bucket list
    const bool inBucket = here.isS3() && !here.bucket().isEmpty();
    const bool file = current && !current->isDirectory();
    const bool content = current && !current->isDeleteMarker;
    const auto provider = m_registry->providerFor(here);
    const Capabilities caps = provider ? provider->capabilities(here) : Capabilities(Capability::None);
    bool aws = false;
    if (m_connections && here.isS3()) {
        const auto profile = m_connections->profile(here.connectionId());
        aws = profile && profile->endpoint.isEmpty();
    }
    const PanelTabs* tabs = tabsOf(panel);
    const bool severalTabs = tabs && tabs->count() > 1;
    const QAction* versions = m_actions.value(QStringLiteral("showVersions"));

    auto set = [this](const char* name, bool enabled) {
        if (QAction* a = m_actions.value(QLatin1String(name)))
            a->setEnabled(enabled);
    };
    // The handlers still check (and explain) the finer cases, e.g. versions that cannot be moved.
    set("view", content);
    set("edit", file && content);
    set("copy", targets);
    set("move", targets && !atConnection);
    set("rename", current && current->type != Entry::Type::Bucket);
    set("mkdir", !search && (atConnection || caps.testFlag(Capability::MakeDirectory)));
    set("delete", targets && (atConnection || panel->showsVersions() || caps.testFlag(Capability::Remove)));
    set("copyS3Uri", targets && here.isS3());
    set("copyUrl", targets && here.isS3());
    set("copyArn", targets && aws);
    set("shareLink", file && content && current->location.isS3());
    set("versionHistory", file && current->location.isS3());
    set("editObjects", targets && inBucket);
    set("restoreArchive", targets && inBucket);
    set("incompleteUploads", inBucket);
    // Checked: stays enabled, so the view can be left from anywhere.
    set("showVersions", (inBucket && !search) || (versions && versions->isChecked()));
    set("browseAsOf", (inBucket && !search) || panel->listOptions().asOf.isValid());
    set("newBucket", here.isS3() && !here.connectionId().isEmpty());
    set("bucketProperties", inBucket || (current && current->type == Entry::Type::Bucket));
    set("containingFolder", current && search);
    set("back", panel->canGoBack());
    set("forward", panel->canGoForward());
    // Not Next/Previous Tab: a disabled shortcut reaches the list, and Ctrl+Tab there is Tab
    // (switch panels).
    set("closeTab", severalTabs);
    const QString syncProblem = m_left && m_right ? syncRefusal() : QString();
    set("synchronize", syncProblem.isEmpty());
    if (QAction* sync = m_actions.value(QStringLiteral("synchronize")))
        sync->setStatusTip(syncProblem); // why it is disabled, on hover
}

ShortcutMap MainWindow::currentShortcuts() const
{
    ShortcutMap out;
    for (auto it = m_actions.cbegin(); it != m_actions.cend(); ++it)
        out.insert(it.key(), it.value()->shortcuts());
    return out;
}

void MainWindow::applyShortcuts(const ShortcutMap& shortcuts)
{
    for (auto it = m_actions.cbegin(); it != m_actions.cend(); ++it)
        it.value()->setShortcuts(shortcuts.value(it.key(), m_defaultShortcuts.value(it.key())));
    updateFunctionKeyBar();
}

void MainWindow::setShortcuts(const ShortcutMap& shortcuts)
{
    QSettings settings;
    saveShortcutOverrides(settings, shortcuts, m_defaultShortcuts);
    applyShortcuts(resolveShortcuts(m_defaultShortcuts, loadShortcutOverrides(settings)));
}

void MainWindow::openStartupLocations(const Location& left, const Location& right, bool newTab)
{
    struct State
    {
        int pending = 0;
        QPointer<PanelTabs> activate; // side of the first location
    };
    auto state = std::make_shared<State>();
    auto finish = [this, state] {
        if (--state->pending > 0)
            return;
        // At the end: opening a tab activates its side, and the folders open in any order.
        if (PanelTabs* tabs = state->activate.data()) {
            setActivePanel(tabs->current());
            tabs->current()->focusView();
        }
        Q_EMIT startupLocationsOpened();
    };
    auto show = [newTab, finish](PanelTabs* tabs, const Location& folder, const Location& select) {
        PanelWidget* panel = newTab ? tabs->addTab(folder) : tabs->current();
        if (newTab)
            panel->selectLocationWhenLoaded(select);
        else
            panel->setLocation(folder, select);
        finish();
    };
    const QList<std::pair<PanelTabs*, Location>> requests = {{m_leftTabs, left}, {m_rightTabs, right}};
    ++state->pending; // released below, after every request has started
    for (const auto& [tabs, location] : requests) {
        if (!location.isValid())
            continue;
        ++state->pending;
        if (!state->activate)
            state->activate = tabs;
        auto provider = m_registry->providerFor(location);
        if (location.isDirectoryLike() || !provider) {
            show(tabs, location, {});
            continue;
        }
        // A file or object: open its folder and select it. Otherwise (an S3 prefix written
        // without the trailing '/', or nothing there yet) open the location as a folder.
        runIo([provider, location] {
            OperationContext ctx;
            return provider->stat(location, ctx);
        }).then(this, [show, tabs, location](const Result<Entry>& entry) {
            if (entry && !entry.value().isDirectory())
                show(tabs, location.parent(), location);
            else
                show(tabs, location.asDirectory(), {});
        });
    }
    finish();
}

void MainWindow::showCommandPalette()
{
    updateActionStates();
    QList<CommandPalette::Item> items;
    for (QAction* a : std::as_const(m_actionOrder)) {
        if (a->objectName() == u"commandPalette")
            continue;
        CommandPalette::Item item;
        item.id = QStringLiteral("action:") + a->objectName();
        item.text = a->text().remove(u'&');
        item.category = m_actionMenus.value(a->objectName());
        if (!a->shortcuts().isEmpty())
            item.shortcut = a->shortcuts().first().toString(QKeySequence::NativeText);
        item.icon = a->icon();
        item.enabled = a->isEnabled();
        item.checkable = a->isCheckable();
        item.checked = a->isChecked();
        item.run = [guard = QPointer<QAction>(a)] {
            if (guard)
                guard->trigger();
        };
        items.push_back(item);
    }
    auto openHere = [this](const Location& l) {
        return [this, l] {
            m_active->setLocation(l);
            m_active->focusView();
        };
    };
    for (const Bookmark& b : m_places->bookmarks()) {
        CommandPalette::Item item;
        item.id = QStringLiteral("bookmark:") + b.location.toString();
        item.text = b.name;
        item.category = tr("Bookmark");
        item.shortcut = placeLabel(b.location);
        item.icon = b.location.isS3() ? QIcon(QStringLiteral(":/icons/cloud.svg"))
                                      : QIcon::fromTheme(QStringLiteral("folder"));
        item.run = openHere(b.location);
        items.push_back(item);
    }
    if (m_connections) {
        const QList<ConnectionProfile> profiles = m_connections->profiles();
        for (const ConnectionProfile& p : profiles) {
            CommandPalette::Item item;
            item.id = QStringLiteral("connection:") + p.id;
            item.text = p.name;
            item.category = tr("Connection");
            item.icon = QIcon(QStringLiteral(":/icons/cloud.svg"));
            item.run = openHere(Location::s3(p.id));
            items.push_back(item);
        }
    }
    for (const Location& l : m_places->recent()) {
        CommandPalette::Item item;
        item.id = QStringLiteral("recent:") + l.toString();
        item.text = placeLabel(l);
        item.category = tr("Recent location");
        item.run = openHere(l);
        items.push_back(item);
    }
    if (!m_palette) {
        m_palette = new CommandPalette(this);
        connect(m_palette, &CommandPalette::itemRun, this, [this](const QString& id) {
            m_paletteRecent.removeAll(id);
            m_paletteRecent.prepend(id);
            while (m_paletteRecent.size() > 10)
                m_paletteRecent.removeLast();
            QSettings().setValue(QStringLiteral("commandPalette/recent"), m_paletteRecent);
        });
    }
    m_palette->open(items, m_paletteRecent);
}

void MainWindow::applyHeaderColors()
{
    m_headerColors = HeaderColors::current();
    QList<QWidget*> widgets = {menuBar(), m_functionKeyBar, m_transferDock, m_quickView, m_logDock};
    widgets += m_leftTabs->tabBar();
    widgets += m_rightTabs->tabBar();
    const QList<PanelWidget*> panels = allPanels();
    for (const PanelWidget* p : panels)
        widgets += p->chromeWidgets();
    for (QWidget* w : std::as_const(widgets))
        applyHeaderPalette(w);
    // The status bar is created on its first message; childEvent() styles it then.
    if (auto* bar = findChild<QStatusBar*>(Qt::FindDirectChildrenOnly))
        applyHeaderPalette(bar);
    // The job list inside the Transfers dock keeps the normal colours, like the file lists.
    QPalette normal;
    if (m_headerColors) {
        for (QPalette::ColorGroup g : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
            for (QPalette::ColorRole r :
                 {QPalette::Window, QPalette::WindowText, QPalette::Button, QPalette::ButtonText})
                normal.setColor(g, r, normal.color(g, r)); // mark as set, so it is not inherited
        }
    }
    m_transferDock->view()->setPalette(normal);
    m_quickView->contentArea()->setPalette(normal);
    m_logDock->view()->setPalette(normal);
    if (m_headerColors && !m_menuBarStyle) {
        m_menuBarStyle = new MenuBarStyle;
        m_menuBarStyle->setParent(this);
    }
    menuBar()->setStyle(m_headerColors ? m_menuBarStyle : nullptr);
    update();
}

void MainWindow::applyHeaderPalette(QWidget* widget) const
{
    // QPalette() is the application palette with nothing marked as set, i.e. "inherit".
    widget->setPalette(m_headerColors ? m_headerColors->apply(QPalette()) : QPalette());
}

void MainWindow::paintEvent(QPaintEvent* event)
{
    QMainWindow::paintEvent(event);
    // Everything not covered by a list (panel and dock margins, splitter gaps, status bar) is
    // transparent, so this extends the title bar's colour over the whole window frame.
    if (m_headerColors) {
        QPainter p(this);
        p.fillRect(rect(),
                   isActiveWindow() ? m_headerColors->background : m_headerColors->inactiveBackground);
    }
}

void MainWindow::childEvent(QChildEvent* event)
{
    QMainWindow::childEvent(event);
    if (event->type() == QEvent::ChildPolished) {
        if (auto* bar = qobject_cast<QStatusBar*>(event->child()))
            applyHeaderPalette(bar);
    }
}

void MainWindow::changeEvent(QEvent* event)
{
    // A colour scheme switch arrives as a new application palette; kdeglobals is updated by then.
    if (event->type() == QEvent::ApplicationPaletteChange)
        applyHeaderColors();
    else if (event->type() == QEvent::ActivationChange)
        update();
    QMainWindow::changeEvent(event);
}

void MainWindow::nextPane()
{
    focusPane(1);
}

void MainWindow::previousPane()
{
    focusPane(-1);
}

void MainWindow::focusPane(int step)
{
    QList<QWidget*> panes{m_active};
    for (QDockWidget* dock :
         {static_cast<QDockWidget*>(m_quickView), static_cast<QDockWidget*>(m_transferDock),
          static_cast<QDockWidget*>(m_logDock)}) {
        if (dock && dock->isVisible())
            panes << dock;
    }
    qsizetype current = 0;
    if (QWidget* focus = QApplication::focusWidget()) {
        for (qsizetype i = 0; i < panes.size(); ++i) {
            if (panes[i] == focus || panes[i]->isAncestorOf(focus))
                current = i;
        }
    }
    const qsizetype n = panes.size();
    QWidget* target = panes[((current + step) % n + n) % n];
    if (target == m_active) {
        m_active->focusView();
        return;
    }
    // The first widget of the dock that takes Tab focus, in focus chain order.
    for (QWidget* w = target->nextInFocusChain(); w && w != target; w = w->nextInFocusChain()) {
        if (target->isAncestorOf(w) && w->isVisible() && w->isEnabled() &&
            (w->focusPolicy() & Qt::TabFocus)) {
            if (QDockWidget* dock = qobject_cast<QDockWidget*>(target); dock && dock->isFloating())
                dock->activateWindow();
            w->setFocus(Qt::ShortcutFocusReason);
            return;
        }
    }
}

PanelWidget* MainWindow::createPanel(QWidget* parent)
{
    auto* panel = new PanelWidget(m_registry, parent);
    // The stack belongs to the left or right PanelTabs (m_leftTabs is set before any tab is added).
    const bool left = m_leftTabs && parent->parentWidget() == m_leftTabs;
    panel->view()->setAccessibleName(left ? tr("Left file list") : tr("Right file list"));
    panel->setPlacesMenuBuilder([this](QMenu* menu, PanelWidget* p) { buildPlacesMenu(menu, p); });
    panel->setAddressResolver([this](const QString& text, const Location& current) {
        return resolveAddress(text, current, m_connections ? m_connections->profiles() : QList<ConnectionProfile>{});
    });
    connect(panel, &PanelWidget::activated, this, &MainWindow::setActivePanel);
    connect(panel, &PanelWidget::switchPanelRequested, this, [this] {
        setActivePanel(otherPanel());
        m_active->focusView();
    });
    connect(panel, &PanelWidget::sideRequested, this, [this](Qt::Edge side) {
        PanelWidget* target = side == Qt::LeftEdge ? m_left : m_right;
        if (!target || target == m_active)
            return;
        setActivePanel(target);
        m_active->focusView();
    });
    connect(panel, &PanelWidget::openFileRequested, this, &MainWindow::openEntry);
    connect(panel, &PanelWidget::searchRequested, this, [this, panel] {
        setActivePanel(panel);
        findFiles();
    });
    // Marks describe both panels together: when one side's listing changes, both go.
    connect(panel, &PanelWidget::compareMarksCleared, this, [this, panel] {
        if (PanelWidget* other = otherSide(panel))
            other->clearCompareMarks();
    });
    connect(panel, &PanelWidget::contextMenuRequested, this,
            [this, panel](const QPoint& pos) { showContextMenu(panel, pos); });
    connect(panel, &PanelWidget::dropRequested, this,
            [this, panel](const EntryList& sources, const Location& sourceDir, const Location& target, bool move) {
                setActivePanel(panel);
                copyOrMoveItems(sources, sourceDir, target, move);
            });
    connect(panel, &PanelWidget::dragExportFailed, this, [this](const QString& message) {
        QMessageBox::warning(this, tr("Drag and Drop"), tr("The items could not be dropped: %1").arg(message));
    });
    connect(panel, &PanelWidget::currentChanged, this, [this, panel] {
        if (panel == m_active && m_quickView)
            m_quickView->setEntry(panel->currentEntry());
        updateActionStates();
    });
    connect(panel, &PanelWidget::selectionChanged, this, &MainWindow::updateActionStates);
    connect(panel, &PanelWidget::locationChanged, this, [this, panel](const Location& location) {
        if (!panel->isSearchResults())
            m_places->addRecent(location);
        updateActionStates();
    });
    for (QWidget* w : panel->chromeWidgets())
        applyHeaderPalette(w);
    return panel;
}

PanelTabs* MainWindow::tabsOf(const PanelWidget* panel) const
{
    if (m_leftTabs && m_leftTabs->indexOf(panel) >= 0)
        return m_leftTabs;
    if (m_rightTabs && m_rightTabs->indexOf(panel) >= 0)
        return m_rightTabs;
    return nullptr;
}

PanelWidget* MainWindow::otherSide(const PanelWidget* panel) const
{
    PanelTabs* tabs = tabsOf(panel);
    if (!tabs)
        return nullptr;
    return tabs == m_leftTabs ? m_right : m_left;
}

QList<PanelWidget*> MainWindow::allPanels() const
{
    QList<PanelWidget*> panels;
    if (m_leftTabs)
        panels += m_leftTabs->panels();
    if (m_rightTabs)
        panels += m_rightTabs->panels();
    return panels;
}

void MainWindow::onTabChanged(PanelTabs* tabs, PanelWidget* current, PanelWidget* previous)
{
    if (tabs == m_leftTabs)
        m_left = current;
    else
        m_right = current;
    // Comparison marks describe the two panels shown together.
    if (previous)
        previous->clearCompareMarks();
    if (!m_active)
        return; // still constructing
    // Switching tabs works on that side, like a click into it.
    setActivePanel(current);
    current->focusView();
}

void MainWindow::newTab()
{
    PanelTabs* tabs = tabsOf(m_active);
    if (!tabs)
        return;
    tabs->addTab();
}

void MainWindow::closeTab()
{
    PanelTabs* tabs = tabsOf(m_active);
    if (!tabs)
        return;
    if (tabs->count() <= 1) {
        statusBar()->showMessage(tr("The last tab of a panel cannot be closed"), 3000);
        return;
    }
    tabs->closeTab(tabs->currentIndex());
}

void MainWindow::nextTab()
{
    if (PanelTabs* tabs = tabsOf(m_active))
        tabs->nextTab();
}

void MainWindow::previousTab()
{
    if (PanelTabs* tabs = tabsOf(m_active))
        tabs->previousTab();
}

void MainWindow::openInNewTab()
{
    PanelTabs* tabs = tabsOf(m_active);
    if (!tabs)
        return;
    // The folder under the cursor (else this one), in the background like Total Commander.
    const auto current = m_active->currentEntry();
    const Location target = current && current->isDirectory() ? current->location : m_active->location();
    if (!target.isValid())
        return;
    tabs->addTab(target, false);
    statusBar()->showMessage(tr("Opened %1 in a new tab").arg(target.displayString()), 3000);
}

QString MainWindow::placeLabel(const Location& location) const
{
    // S3 addresses name the connection by id; show its name where it differs.
    QString text = location.displayString();
    if (location.isS3() && !location.connectionId().isEmpty() && m_connections) {
        if (auto profile = m_connections->profile(location.connectionId());
            profile && profile->name != location.connectionId()) {
            text = QStringLiteral("%1  (%2)").arg(text, profile->name);
        }
    }
    return text;
}

void MainWindow::addBookmarkActions(QMenu* menu, PanelWidget* panel, bool numbered)
{
    const QList<Bookmark>& bookmarks = m_places->bookmarks();
    QPointer<PanelWidget> guard(panel);
    for (qsizetype i = 0; i < bookmarks.size(); ++i) {
        const Bookmark& b = bookmarks[i];
        QString text = b.name;
        text.replace(u'&', QStringLiteral("&&"));
        if (numbered && i < 9)
            text = QStringLiteral("&%1  %2").arg(i + 1).arg(text);
        QAction* a = menu->addAction(b.location.isS3() ? QIcon(QStringLiteral(":/icons/cloud.svg"))
                                                       : QIcon::fromTheme(QStringLiteral("folder")),
                                     text, this, [guard, location = b.location] {
                                         if (guard)
                                             guard->setLocation(location);
                                     });
        a->setToolTip(placeLabel(b.location));
        a->setStatusTip(placeLabel(b.location));
    }
}

void MainWindow::addRecentActions(QMenu* menu, PanelWidget* panel)
{
    QPointer<PanelWidget> guard(panel);
    const QList<Location>& recent = m_places->recent();
    for (const Location& l : recent) {
        QString text = placeLabel(l);
        text.replace(u'&', QStringLiteral("&&"));
        menu->addAction(text, this, [guard, l] {
            if (guard)
                guard->setLocation(l);
        });
    }
    if (recent.isEmpty()) {
        menu->addAction(tr("No recent locations"))->setEnabled(false);
        return;
    }
    menu->addSeparator();
    menu->addAction(tr("Clear Recent Locations"), m_places, &PlacesStore::clearRecent);
}

void MainWindow::populateBookmarksMenu(QMenu* menu)
{
    menu->clear();
    menu->addAction(m_actions.value(QStringLiteral("addBookmark")));
    menu->addAction(m_actions.value(QStringLiteral("manageBookmarks")));
    if (m_places->bookmarks().isEmpty())
        return;
    menu->addSeparator();
    addBookmarkActions(menu, m_active, true);
}

void MainWindow::addBookmark()
{
    const Location here = m_active->location();
    if (!here.isValid())
        return;
    if (const int index = m_places->bookmarkIndex(here); index >= 0) {
        statusBar()->showMessage(
            tr("%1 is bookmarked already as \"%2\"").arg(here.displayString(), m_places->bookmarks()[index].name),
            5000);
        return;
    }
    QString proposal = PlacesStore::defaultName(here);
    if (here.isS3Connection() && m_connections) {
        if (auto profile = m_connections->profile(here.connectionId()))
            proposal = profile->name;
    }
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Add Bookmark"),
                                               tr("Bookmark %1 as:").arg(here.displayString()), QLineEdit::Normal,
                                               proposal, &ok);
    if (!ok)
        return;
    m_places->addBookmark(Bookmark{name, here});
    statusBar()->showMessage(tr("Bookmarked %1").arg(here.displayString()), 3000);
}

void MainWindow::manageBookmarks()
{
    BookmarksDialog dialog(m_places->bookmarks(), this);
    if (dialog.exec() == QDialog::Accepted)
        m_places->setBookmarks(dialog.bookmarks());
}

void MainWindow::showRecentLocations()
{
    QMenu menu(this);
    addRecentActions(&menu, m_active);
    // Below the address row of the active panel.
    const QWidget* anchor = m_active->chromeWidgets().value(0, m_active);
    menu.exec(anchor->mapToGlobal(QPoint(0, anchor->height())));
}

void MainWindow::savePlaces() const
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("places"));
    m_places->save(settings);
}

void MainWindow::buildPlacesMenu(QMenu* menu, PanelWidget* panel)
{
    auto go = [panel](const Location& l) { return [panel, l] { panel->setLocation(l); }; };
    const QString home = QDir::homePath();
    menu->addAction(QIcon::fromTheme(QStringLiteral("user-home")), tr("Home"), panel,
                    go(Location::local(home)));
#ifdef Q_OS_WIN
    for (const QFileInfo& drive : QDir::drives()) {
        const QString path = drive.absolutePath();
        QStorageInfo storage(path);
        QString label = QDir::toNativeSeparators(path);
        if (storage.isValid() && !storage.displayName().isEmpty() && storage.displayName() != path)
            label += QStringLiteral("  ") + storage.displayName();
        menu->addAction(QIcon::fromTheme(QStringLiteral("drive-harddisk")), label, panel,
                        go(Location::local(path)));
    }
#else
    menu->addAction(QIcon::fromTheme(QStringLiteral("drive-harddisk")), tr("Root (/)"), panel,
                    go(Location::local(QStringLiteral("/"))));
    const QList<QStorageInfo> volumes = QStorageInfo::mountedVolumes();
    for (const QStorageInfo& storage : volumes) {
        const QString root = storage.rootPath();
        if (!storage.isValid() || !storage.isReady() || root == u"/")
            continue;
        if (!(root.startsWith(QStringLiteral("/run/media/")) || root.startsWith(QStringLiteral("/media/")) ||
              root.startsWith(QStringLiteral("/mnt/"))))
            continue;
        menu->addAction(QIcon::fromTheme(QStringLiteral("drive-removable-media")),
                        QStringLiteral("%1  (%2)").arg(storage.displayName(), root), panel,
                        go(Location::local(root)));
    }
#endif
    if (m_connections) {
        menu->addSection(tr("S3 Connections"));
        const QList<ConnectionProfile> profiles = m_connections->profiles();
        for (const ConnectionProfile& p : profiles)
            menu->addAction(QIcon(QStringLiteral(":/icons/cloud.svg")), p.name, panel,
                            go(Location::s3(p.id)));
        menu->addAction(tr("All Connections"), panel, go(Location::s3Root()));
        menu->addAction(m_actions.value(QStringLiteral("connections")));
    }
    if (!m_places->bookmarks().isEmpty()) {
        menu->addSection(tr("Bookmarks"));
        addBookmarkActions(menu, panel, false);
    }
    menu->addSeparator();
    addRecentActions(menu->addMenu(tr("Recent Locations")), panel);
    if (PanelWidget* other = otherSide(panel))
        menu->addAction(tr("Same as Other Panel"), panel, go(other->location()));
}

// ---------------------------------------------------------------------------
// Panels
// ---------------------------------------------------------------------------

void MainWindow::setActivePanel(PanelWidget* panel)
{
    if (!panel || panel == m_active)
        return;
    m_active = panel;
    const QList<PanelWidget*> panels = allPanels();
    for (PanelWidget* p : panels)
        p->setActive(p == panel);
    if (QAction* versions = m_actions.value(QStringLiteral("showVersions")))
        versions->setChecked(panel->listOptions().versions);
    if (m_quickView)
        m_quickView->setEntry(panel->currentEntry());
    updateActionStates();
}

void MainWindow::refreshActive()
{
    if (m_active->isSearchResults())
        m_active->rerunSearch();
    else
        m_active->refresh();
}

void MainWindow::calculateFolderSizes()
{
    m_active->calculateFolderSizes();
}

void MainWindow::toggleHidden()
{
    const bool show = m_actions.value(QStringLiteral("showHidden"))->isChecked();
    const QList<PanelWidget*> panels = allPanels();
    for (PanelWidget* p : panels)
        p->setShowHidden(show);
}

void MainWindow::toggleFunctionKeyBar()
{
    setFunctionKeyBarVisible(m_actions.value(QStringLiteral("showFunctionKeyBar"))->isChecked());
}

void MainWindow::setFunctionKeyBarVisible(bool visible)
{
    m_functionKeyBar->setVisible(visible);
    // Without the bar, keep a 2 px gap under the panels instead of letting them touch the bottom edge.
    QMargins margins = centralWidget()->layout()->contentsMargins();
    margins.setBottom(visible ? 0 : 2);
    centralWidget()->layout()->setContentsMargins(margins);
}

void MainWindow::swapPanels()
{
    const Location l = m_left->location();
    const Location r = m_right->location();
    m_left->setLocation(r);
    m_right->setLocation(l);
}

void MainWindow::targetToOther()
{
    // Open the current directory entry (or this panel's location) in the other panel.
    const auto current = m_active->currentEntry();
    if (current && current->isDirectory())
        otherPanel()->setLocation(current->location);
    else
        otherPanel()->setLocation(m_active->location());
}

void MainWindow::selectAll()
{
    m_active->selectAll();
}
void MainWindow::deselectAll()
{
    m_active->deselectAll();
}
void MainWindow::invertSelection()
{
    m_active->invertSelection();
}
bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::MouseButtonPress && event->type() != QEvent::MouseButtonDblClick)
        return QMainWindow::eventFilter(watched, event);
    const Qt::MouseButton button = static_cast<QMouseEvent*>(event)->button();
    if (button != Qt::BackButton && button != Qt::ForwardButton)
        return QMainWindow::eventFilter(watched, event);
    // Act on the panel under the cursor, making it active as a click would.
    const QList<PanelWidget*> panels = allPanels();
    for (QObject* o = watched; o; o = o->parent()) {
        auto* panel = qobject_cast<PanelWidget*>(o);
        if (!panel || !panels.contains(panel))
            continue;
        setActivePanel(panel);
        panel->focusView();
        if (button == Qt::BackButton)
            panel->goBack();
        else
            panel->goForward();
        return true; // consumed: stops the press propagating to parents (and firing twice)
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::goBack()
{
    m_active->goBack();
}
void MainWindow::goForward()
{
    m_active->goForward();
}
void MainWindow::goHome()
{
    m_active->goHome();
}
void MainWindow::editAddress()
{
    m_active->editAddress();
}
void MainWindow::quickFilter()
{
    m_active->showQuickFilter();
}

void MainWindow::findFiles()
{
    PanelWidget* panel = m_active;
    const Location root = panel->location();
    if (!root.isValid())
        return;
    if (root.isS3() && root.bucket().isEmpty()) {
        QMessageBox::information(this, tr("Find Files"), tr("Open a bucket to search in it."));
        return;
    }
    if (root.isLocal() && root.localPath().isEmpty()) {
        QMessageBox::information(this, tr("Find Files"), tr("Open a drive to search in it."));
        return;
    }
    SearchCriteria initial;
    if (panel->isSearchResults()) {
        initial = panel->searchCriteria();
    } else if (m_lastSearch) {
        initial = *m_lastSearch;
    } else {
        initial.includeHidden = panel->showHidden();
    }
    SearchDialog dialog(root, initial, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    m_lastSearch = dialog.criteria();
    panel->startSearch(root, *m_lastSearch);
    panel->focusView();
}

void MainWindow::comparePanels()
{
    QSettings settings;
    CompareDialog dialog(CompareDialog::load(settings), this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    CompareDialog::save(settings, dialog.options());
    comparePanelsWith(dialog.options());
}

void MainWindow::comparePanelsWith(const CompareOptions& requested)
{
    const Location left = m_left->location();
    const Location right = m_right->location();
    auto refuse = [this](const QString& text) {
        QMessageBox::information(this, tr("Compare Panels"), text);
        Q_EMIT compareFinished();
    };
    if (!left.isValid() || !right.isValid())
        return refuse(tr("Both panels need to show a folder."));
    if (m_left->showsVersions() || m_right->showsVersions())
        return refuse(tr("Leave the versions view to compare the panels."));
    if (left == right && m_left->isSearchResults() == m_right->isSearchResults())
        return refuse(tr("Both panels show the same folder."));

    CompareOptions options = requested;
#ifdef Q_OS_WIN
    if (left.isLocal() && right.isLocal())
        options.caseSensitivity = Qt::CaseInsensitive;
#endif
    const CompareItems leftItems = m_left->compareItems();
    const CompareItems rightItems = m_right->compareItems();
    const bool partial = m_left->model()->canFetchMore({}) || m_right->model()->canFetchMore({});
    m_left->clearCompareMarks();
    m_right->clearCompareMarks();

    auto* progress = new QProgressDialog(tr("Comparing contents…"), tr("Cancel"), 0, 0, this);
    progress->setWindowModality(Qt::WindowModal);
    progress->setMinimumDuration(500);
    auto ctx = std::make_shared<OperationContext>();
    QPointer<QProgressDialog> guard(progress);
    ctx->setProgressHandler([guard](qint64 done, qint64 total) {
        QMetaObject::invokeMethod(
            guard.data(),
            [guard, done, total] {
                if (!guard)
                    return;
                guard->setMaximum(int(total));
                guard->setValue(int(done));
            },
            Qt::QueuedConnection);
    });
    connect(progress, &QProgressDialog::canceled, this, [ctx] { ctx->cancel(); });
    runIo([leftItems, rightItems, options, ctx, comparer = makeContentComparer(m_registry)] {
        return compareListings(leftItems, rightItems, options, comparer, *ctx);
    }).then(this, [this, progress, left, right, partial, leftPanel = QPointer<PanelWidget>(m_left),
                   rightPanel = QPointer<PanelWidget>(m_right)](const Result<CompareResult>& result) {
        progress->reset();
        progress->deleteLater();
        if (!result) {
            logError(tr("Compare Panels"), result.error());
            statusBar()->showMessage(result.error().isCancelled() ? tr("Comparison cancelled")
                                                                  : result.error().toString(),
                                     5000);
            Q_EMIT compareFinished();
            return;
        }
        if (leftPanel != m_left || rightPanel != m_right || m_left->location() != left ||
            m_right->location() != right) {
            statusBar()->showMessage(tr("A panel changed during the comparison; compare again."), 5000);
            Q_EMIT compareFinished();
            return;
        }
        const CompareResult& r = result.value();
        m_left->showCompareMarks(r.left, r.leftSummary);
        m_right->showCompareMarks(r.right, r.rightSummary);
        QStringList notes;
        if (r.leftSummary.errors > 0)
            notes.push_back(tr("%n content check(s) failed; see the tooltips in the comparison column.", nullptr,
                               r.leftSummary.errors));
        if (partial)
            notes.push_back(tr("Only the items loaded so far were compared (scroll down to load more)."));
        if (!notes.isEmpty())
            statusBar()->showMessage(notes.join(u' '), 10000);
        Q_EMIT compareFinished();
    });
}

QString MainWindow::syncRefusal() const
{
    const Location left = m_left->location();
    const Location right = m_right->location();
    auto isFolder = [](const Location& l) { return l.isLocal() || (l.isS3() && !l.bucket().isEmpty()); };
    if (!left.isValid() || !right.isValid() || !isFolder(left) || !isFolder(right))
        return tr("Both panels need to show a folder (on S3: a bucket or a folder in it).");
    if (m_left->showsVersions() || m_right->showsVersions())
        return tr("Leave the versions view to synchronize the panels.");
    const Location l = left.asDirectory();
    const Location r = right.asDirectory();
    if (l == r)
        return tr("Both panels show the same folder.");
    if (l.isAncestorOf(r) || r.isAncestorOf(l))
        return tr("One folder is inside the other.");
    return {};
}

void MainWindow::synchronizeFolders()
{
    if (const QString problem = syncRefusal(); !problem.isEmpty()) {
        QMessageBox::information(this, tr("Synchronize Folders"), problem);
        return;
    }
    QSettings settings;
    SyncOptions options = SyncDialog::load(settings);
#ifdef Q_OS_WIN
    if (m_left->location().isLocal() && m_right->location().isLocal())
        options.compare.caseSensitivity = Qt::CaseInsensitive;
#endif
    SyncDialog dialog(m_registry, m_left->location(), m_right->location(), options, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    queueSync(dialog.plan());
}

QList<TransferJob*> MainWindow::queueSync(const SyncPlan& plan)
{
    QList<TransferJob*> jobs;
    const QList<TransferRequest> requests = syncRequests(plan, m_lastOptions);
    for (const TransferRequest& request : requests)
        jobs.push_back(startTransfer(request));
    return jobs;
}

void MainWindow::goToContainingFolder()
{
    if (const auto current = m_active->currentEntry())
        m_active->revealEntry(*current);
}

void MainWindow::pruneSearchResults(const TransferJob* job)
{
    if (job->kind() != TransferKind::Delete && job->kind() != TransferKind::Move &&
        job->kind() != TransferKind::Sync)
        return;
    const EntryList sources =
        job->kind() == TransferKind::Sync ? job->request().removals : job->request().sources;
    if (sources.isEmpty())
        return;
    auto removedBy = [sources](const Entry& e) {
        return std::any_of(sources.cbegin(), sources.cend(), [&e](const Entry& source) {
            return source.location == e.location ||
                   (source.isDirectory() && source.location.asDirectory().isAncestorOf(e.location));
        });
    };
    const QList<PanelWidget*> panels = allPanels();
    for (PanelWidget* panel : panels) {
        if (!panel->isSearchResults())
            continue;
        if (job->state() == JobState::Done) {
            panel->removeResults(removedBy);
            continue;
        }
        // Failed or cancelled: some sources are gone, some not. Ask the provider.
        EntryList affected;
        for (const Entry& e : panel->model()->entries()) {
            if (removedBy(e))
                affected.push_back(e);
        }
        if (affected.isEmpty())
            continue;
        QPointer<PanelWidget> guard(panel);
        runIo([registry = m_registry, affected] {
            QSet<Location> gone;
            OperationContext ctx;
            for (const Entry& e : affected) {
                auto provider = registry->providerFor(e.location);
                if (!provider)
                    continue;
                auto exists = provider->exists(e.location, ctx);
                if (exists && !exists.value())
                    gone.insert(e.location);
            }
            return gone;
        }).then(this, [guard](const QSet<Location>& gone) {
            if (guard && !gone.isEmpty())
                guard->removeResults([&gone](const Entry& e) { return gone.contains(e.location); });
        });
    }
}

void MainWindow::goRoot()
{
    const Location here = m_active->location();
    Location root = here;
    if (here.isS3() && !here.bucket().isEmpty())
        root = Location::s3(here.connectionId(), here.bucket()); // bucket root
    else
        while (root.parent().isValid() && !(root.isLocal() && root.isDirectoryLike()))
            root = root.parent();
    m_active->setLocation(root);
}

void MainWindow::leftPlaces()
{
    setActivePanel(m_left);
    m_left->focusView();
    m_left->showPlacesMenu();
}

void MainWindow::rightPlaces()
{
    setActivePanel(m_right);
    m_right->focusView();
    m_right->showPlacesMenu();
}

void MainWindow::copyLocation()
{
    const EntryList entries = m_active->targetEntries();
    QStringList lines;
    for (const Entry& e : entries)
        lines.push_back(e.location.displayString());
    if (lines.isEmpty())
        lines.push_back(m_active->location().displayString());
    QApplication::clipboard()->setText(lines.join(u'\n'));
    statusBar()->showMessage(tr("Copied %n location(s) to the clipboard", nullptr, int(lines.size())), 3000);
}

// ---------------------------------------------------------------------------
// File operations
// ---------------------------------------------------------------------------

Location MainWindow::resolveTarget(const QString& text, const Location& base, bool* isDirectory)
{
    const QString trimmed = text.trimmed();
    const bool trailing = trimmed.endsWith(u'/') || trimmed.endsWith(u'\\');
    if (isDirectory)
        *isDirectory = trailing;
    Location target = Location::fromString(trimmed);
    if (target.isValid())
        return target;
    // Relative to the source directory.
    target = base;
    const QStringList parts = QDir::fromNativeSeparators(trimmed).split(u'/', Qt::SkipEmptyParts);
    for (qsizetype i = 0; i < parts.size(); ++i) {
        const QString& part = parts[i];
        if (part == u".")
            continue;
        const bool last = i == parts.size() - 1;
        target = part == u".." ? target.parent() : target.child(part, !last || trailing);
        if (!target.isValid())
            return {};
    }
    return target;
}

TransferJob* MainWindow::startTransfer(const TransferRequest& request)
{
    TransferJob* job = m_transfers->enqueue(request);
    if (request.kind != TransferKind::Delete || request.sources.size() > 1)
        m_transferDock->show();
    statusBar()->showMessage(tr("Queued: %1").arg(job->title()), 3000);
    return job;
}

int MainWindow::restoreTransfers()
{
    const int n = m_transfers->restore();
    if (n > 0) {
        m_transferDock->show();
        statusBar()->showMessage(
            m_transfers->settings().resumeOnStartup
                ? tr("Resuming %n interrupted transfer(s)", nullptr, n)
                : tr("%n interrupted transfer(s) restored; resume them in the Transfers panel", nullptr, n),
            8000);
    }
    return n;
}

void MainWindow::onTransferFinished(TransferJob* job)
{
    const QList<PanelWidget*> panels = allPanels();
    for (PanelWidget* p : panels)
        p->refreshWhenShown();
    pruneSearchResults(job);
    const QList<TransferFailure> failures = job->failures();
    switch (job->state()) {
    case JobState::Done:
        statusBar()->showMessage(tr("Done: %1").arg(job->title()), 5000);
        break;
    case JobState::Failed:
        statusBar()->showMessage(tr("%1: %n error(s)", nullptr, int(failures.size())).arg(job->title()),
                                 8000);
        m_transferDock->show();
        break;
    case JobState::Cancelled:
        statusBar()->showMessage(tr("Cancelled: %1").arg(job->title()), 4000);
        break;
    default:
        break;
    }
    if (!isActiveWindow() && job->kind() != TransferKind::Delete)
        QApplication::alert(this);
    Q_EMIT transferFinished(job);
}

void MainWindow::onConflictRequested(TransferJob* job, const ConflictInfo& info)
{
    m_pendingConflicts.push_back({QPointer<TransferJob>(job), info});
    if (!m_conflictOpen)
        QTimer::singleShot(0, this, &MainWindow::showNextConflict);
}

void MainWindow::showNextConflict()
{
    if (m_conflictOpen)
        return;
    while (!m_pendingConflicts.isEmpty()) {
        // Raw pointers read once from the QPointer: GCC -Wnull-dereference can't follow repeated reads.
        const auto [guard, info] = m_pendingConflicts.takeFirst();
        const TransferJob* job = guard.data();
        if (!job || !job->isRunning())
            continue;
        m_conflictOpen = true;
        const ConflictAnswer answer = ConflictDialog::ask(info, this);
        m_conflictOpen = false;
        if (TransferJob* live = guard.data()) // the job may have gone while the dialog was open
            live->answerConflict(answer);
    }
}

void MainWindow::transferSettings()
{
    openSettings(static_cast<int>(SettingsDialog::Page::Transfers));
}

void MainWindow::showSettings()
{
    openSettings(static_cast<int>(SettingsDialog::Page::General));
}

void MainWindow::openSettings(int page)
{
    SettingsDialog dialog(m_transfers->settings(), this);
    dialog.setCurrentPage(static_cast<SettingsDialog::Page>(page));
    if (dialog.exec() != QDialog::Accepted)
        return;
    QSettings settings;
    const TransferSettings transfers = dialog.transferSettings();
    m_transfers->setSettings(transfers);
    transfers.save(settings);

    const ProxySettings proxy = dialog.proxy();
    if (const std::optional<QString> password = dialog.proxyPassword()) {
        if (VoidResult stored = network::setProxyPassword(*password); !stored)
            showErrorMessage(this, tr("Settings"), stored.error()); // the rest still applies
    }
    proxy.save(settings);
    network::setProxy(proxy);
    if (updates::kAvailable)
        updates::setEnabled(dialog.checkForUpdates());

    if (dialog.language() != languageSetting()) {
        setLanguageSetting(dialog.language());
        // Every window builds its texts once, at construction: the language applies on restart.
        statusBar()->showMessage(tr("The new language is used after restarting S3 File Manager."), 8000);
    }
}

void MainWindow::pauseAllTransfers()
{
    m_transfers->pauseAll();
}

void MainWindow::resumeAllTransfers()
{
    m_transfers->resumeAll();
}

void MainWindow::clearFinishedTransfers()
{
    m_transfers->clearFinished();
}

bool MainWindow::checkVersionSelection(const EntryList& items, bool move)
{
    if (!m_active->showsVersions())
        return true;
    QString problem;
    for (const Entry& e : items) {
        if (e.isDeleteMarker)
            problem = tr("Delete markers cannot be copied.");
        else if (move && !e.versionId.isEmpty())
            problem = tr("Versions cannot be moved or renamed; copy them, or use Version History.");
        else if (e.isDirectory() && m_active->listOptions().asOf.isValid())
            problem = tr("Folders would be copied with their current contents. Leave the \"as of\" view to "
                         "copy folders, or select the files.");
    }
    if (problem.isEmpty())
        return true;
    QMessageBox::information(this, tr("Versions View"), problem);
    return false;
}

void MainWindow::copyOrMove(bool move)
{
    copyOrMoveItems(m_active->targetEntries(), m_active->location(), otherPanel()->location(), move);
}

void MainWindow::copyOrMoveItems(const EntryList& items, const Location& sourceDir, const Location& otherDir,
                                 bool move)
{
    if (items.isEmpty() || !checkVersionSelection(items, move))
        return;

    QString defaultTarget;
    if (otherDir == sourceDir && items.size() == 1) {
        defaultTarget = items.first().name;
    } else {
        defaultTarget = otherDir.displayString();
        if (otherDir.isLocal() && !defaultTarget.endsWith(QDir::separator()))
            defaultTarget += QDir::separator();
    }
    const QString what = items.size() == 1 ? QStringLiteral("\"%1\"").arg(items.first().name)
                                           : tr("%n item(s)", nullptr, int(items.size()));
    QString prompt = (move ? tr("Move %1 to:") : tr("Copy %1 to:")).arg(what);
    if (move && sourceDir.isS3())
        prompt += u'\n' + tr("S3 has no rename: objects are copied, then the originals are deleted.");
    TargetDialog dialog(move ? tr("Move") : tr("Copy"), prompt, defaultTarget, this);
    dialog.setOptions(m_lastOptions);
    if (dialog.exec() != QDialog::Accepted)
        return;
    m_lastOptions = dialog.options();
    bool isDir = false;
    const Location target = resolveTarget(dialog.target(), sourceDir, &isDir);
    if (!target.isValid()) {
        QMessageBox::warning(this, dialog.windowTitle(), tr("Invalid destination: %1").arg(dialog.target()));
        return;
    }
    TransferRequest request;
    request.kind = move ? TransferKind::Move : TransferKind::Copy;
    request.sources = items;
    request.destination = target;
    request.destinationIsDirectory = isDir || items.size() > 1;
    request.options = m_lastOptions;
    startTransfer(request);
}

void MainWindow::renameCurrent()
{
    const auto current = m_active->currentEntry();
    if (!current || !checkVersionSelection({*current}, true))
        return;
    bool ok = false;
    QString name =
        QInputDialog::getText(this, tr("Rename"), tr("New name:"), QLineEdit::Normal, current->name, &ok);
    name = name.trimmed();
    if (!ok || name.isEmpty() || name == current->name)
        return;
    if (name.contains(u'/') || (current->location.isLocal() && name.contains(u'\\'))) {
        QMessageBox::warning(this, tr("Rename"), tr("The name must not contain path separators."));
        return;
    }
    TransferRequest request;
    request.kind = TransferKind::Move;
    request.sources = {*current};
    request.destination = current->location.parent().child(name, current->isDirectory());
    PanelWidget* panel = m_active;
    const Location newLocation = request.destination;
    TransferJob* job = startTransfer(request);
    connect(job, &TransferJob::finished, panel,
            [panel, newLocation] { panel->selectLocationWhenLoaded(newLocation); });
}

void MainWindow::makeDirectory()
{
    if (m_active->isSearchResults()) {
        statusBar()->showMessage(tr("Folders cannot be created in search results"), 4000);
        return;
    }
    const Location dir = m_active->location();
    if (dir.isS3Connection()) {
        createBucket();
        return;
    }
    auto provider = m_registry->providerFor(dir);
    if (!provider || !provider->capabilities(dir).testFlag(Capability::MakeDirectory)) {
        statusBar()->showMessage(tr("Folders cannot be created here"), 4000);
        return;
    }
    bool ok = false;
    const QString name =
        QInputDialog::getText(this, tr("New Folder"), tr("Folder name (use / for nested folders):"),
                              QLineEdit::Normal, QString(), &ok)
            .trimmed();
    if (!ok || name.isEmpty())
        return;
    bool unused = false;
    const Location target = resolveTarget(name + u'/', dir, &unused);
    if (!target.isValid() || !dir.isAncestorOf(target)) {
        QMessageBox::warning(this, tr("New Folder"), tr("Invalid folder name: %1").arg(name));
        return;
    }
    // Select the first new path component once the listing refreshes.
    Location firstLevel = target;
    while (firstLevel.parent().isValid() && firstLevel.parent() != dir &&
           firstLevel.parent().asDirectory() != dir)
        firstLevel = firstLevel.parent();
    QPointer<PanelWidget> panel = m_active; // a tab may be closed meanwhile
    runIo([provider, target] {
        OperationContext ctx;
        return provider->makeDirectory(target, ctx);
    }).then(this, [this, panel, firstLevel](const VoidResult& result) {
        if (!result) {
            showErrorMessage(this, tr("New Folder"), result.error());
            return;
        }
        if (PanelWidget* p = panel.data()) {
            p->selectLocationWhenLoaded(firstLevel);
            p->refresh();
        }
    });
}

void MainWindow::deleteSelection()
{
    const EntryList items = m_active->targetEntries();
    if (items.isEmpty())
        return;
    if (m_active->showsVersions()) {
        EntryList versions;
        for (const Entry& e : items) {
            if (e.isDirectory()) {
                QMessageBox::information(
                    this, tr("Delete"),
                    tr("In the versions view only versions can be deleted. Leave it to delete "
                       "folders."));
                return;
            }
            versions.push_back(e);
        }
        deleteVersions(versions);
        return;
    }
    if (items.first().type == Entry::Type::Bucket) {
        if (items.size() > 1) {
            QMessageBox::information(this, tr("Delete Bucket"), tr("Delete buckets one at a time."));
            return;
        }
        deleteBucket(items.first());
        return;
    }
    auto provider = m_registry->providerFor(items.first().location);
    if (!provider || !provider->capabilities(items.first().location).testFlag(Capability::Remove)) {
        statusBar()->showMessage(tr("These items cannot be deleted here"), 4000);
        return;
    }
    QString question;
    if (items.size() == 1)
        question =
            items.first().isDirectory()
                ? tr("Permanently delete the folder \"%1\" and everything in it?").arg(items.first().name)
                : tr("Permanently delete \"%1\"?").arg(items.first().name);
    else
        question = tr("Permanently delete %n selected item(s)?", nullptr, int(items.size()));
    QMessageBox box(QMessageBox::Warning, tr("Delete"), question, QMessageBox::Yes | QMessageBox::Cancel,
                    this);
    box.setDefaultButton(QMessageBox::Cancel);
    if (items.size() > 1) {
        QStringList names;
        for (const Entry& e : items)
            names.push_back(e.name + (e.isDirectory() ? QStringLiteral("/") : QString()));
        box.setDetailedText(names.join(u'\n'));
    }
    if (box.exec() != QMessageBox::Yes)
        return;
    TransferRequest request;
    request.kind = TransferKind::Delete;
    request.sources = items;
    m_active->deselectAll();
    startTransfer(request);
}

void MainWindow::openEntry(const Entry& entry)
{
    if (entry.location.isLocal()) {
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(entry.location.localPath())))
            statusBar()->showMessage(tr("No application to open %1").arg(entry.name), 4000);
        return;
    }
    m_remote->fetch(entry, RemoteFiles::Purpose::Open);
}

void MainWindow::viewCurrent()
{
    const auto current = m_active->currentEntry();
    if (!current)
        return;
    if (current->isDirectory()) {
        m_active->setLocation(current->location);
        return;
    }
    if (current->isDeleteMarker) {
        statusBar()->showMessage(tr("A delete marker has no content"), 4000);
        return;
    }
    if (current->location.isLocal()) {
        auto* viewer =
            new ViewerDialog(current->location.localPath(), current->location.displayString(), this);
        viewer->setAttribute(Qt::WA_DeleteOnClose);
        viewer->show();
        return;
    }
    m_remote->fetch(*current, RemoteFiles::Purpose::View);
}

void MainWindow::editCurrent()
{
    const auto current = m_active->currentEntry();
    if (!current || current->isDirectory())
        return;
    if (current->location.isLocal())
        openEntry(*current);
    else
        m_remote->fetch(*current, RemoteFiles::Purpose::Edit);
}

void MainWindow::showProperties()
{
    std::optional<Entry> entry = m_active->currentEntry();
    if (!entry) {
        // Properties of the panel's own location.
        Entry here;
        here.location = m_active->location();
        here.name = here.location.name().isEmpty() ? here.location.displayString() : here.location.name();
        here.type = here.location.isS3Bucket() ? Entry::Type::Bucket : Entry::Type::Directory;
        entry = here;
    }
    if (entry->type == Entry::Type::Bucket && entry->location.isS3Bucket()) {
        bucketProperties();
        return;
    }
    std::optional<ConnectionProfile> profile;
    if (m_connections && entry->location.isS3())
        profile = m_connections->profile(entry->location.connectionId());
    PropertiesDialog dialog(m_registry, *entry, profile, this);
    dialog.setConnectionStore(m_connections);
    connect(&dialog, &PropertiesDialog::objectChanged, this, [this](const Location& changed) {
        const QList<PanelWidget*> panels = allPanels();
        for (PanelWidget* p : panels) {
            if (p->location().isAncestorOf(changed))
                p->refreshWhenShown();
        }
    });
    dialog.exec();
}

void MainWindow::editObjects()
{
    const EntryList items = m_active->targetEntries();
    const Location here = m_active->location();
    auto service = S3ObjectService::forLocation(*m_registry, here);
    if (items.isEmpty() || !service || here.bucket().isEmpty()) {
        statusBar()->showMessage(tr("Select S3 objects or folders to edit"), 4000);
        return;
    }
    const QString what = items.size() == 1 ? QStringLiteral("\"%1\"").arg(items.first().name)
                                           : tr("%n selected item(s)", nullptr, int(items.size()));
    ObjectEditDialog dialog(what, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const BulkObjectChange change = dialog.change();

    auto* progress = new QProgressDialog(tr("Updating objects…"), tr("Cancel"), 0, 0, this);
    progress->setWindowModality(Qt::WindowModal);
    progress->setMinimumDuration(300);
    auto ctx = std::make_shared<OperationContext>();
    QPointer<QProgressDialog> guard(progress);
    ctx->setProgressHandler([guard](qint64 done, qint64 total) {
        QMetaObject::invokeMethod(
            guard.data(),
            [guard, done, total] {
                if (!guard)
                    return;
                guard->setMaximum(int(total));
                guard->setValue(int(done));
            },
            Qt::QueuedConnection);
    });
    connect(progress, &QProgressDialog::canceled, this, [ctx] { ctx->cancel(); });
    runIo([service, items, change, ctx] {
        return service->applyBulk(items, change, *ctx);
    }).then(this, [this, progress, ctx](const S3ObjectService::BulkReport& report) {
        progress->reset();
        progress->deleteLater();
        m_active->refresh();
        if (report.failures.isEmpty()) {
            statusBar()->showMessage(ctx->isCancelled()
                                         ? tr("Cancelled after %n object(s)", nullptr, report.done)
                                         : tr("Updated %n object(s)", nullptr, report.done),
                                     5000);
            return;
        }
        QStringList lines;
        for (const auto& [item, error] : report.failures) {
            logError(item, error);
            lines.push_back(item + QStringLiteral(": ") + error.toString());
        }
        QMessageBox box(QMessageBox::Warning, tr("Edit Objects"),
                        tr("%1 of %n object(s) updated; %2 failed.", nullptr, report.objects)
                            .arg(report.done)
                            .arg(report.failures.size()),
                        QMessageBox::Close, this);
        box.setDetailedText(lines.join(u'\n'));
        box.exec();
    });
}

void MainWindow::toggleVersions()
{
    const Location here = m_active->location();
    QAction* action = m_actions.value(QStringLiteral("showVersions"));
    const bool on = action->isChecked();
    if (m_active->isSearchResults()) {
        action->setChecked(m_active->showsVersions());
        statusBar()->showMessage(tr("Close the search results first"), 4000);
        return;
    }
    if (on && (!here.isS3() || here.bucket().isEmpty())) {
        action->setChecked(false);
        statusBar()->showMessage(tr("Versions can be shown inside S3 buckets"), 4000);
        return;
    }
    ListOptions options;
    options.versions = on;
    m_active->setListOptions(options);
    if (!on)
        return;
    auto service = S3VersionService::forLocation(*m_registry, here);
    if (!service)
        return;
    const QString& bucket = here.bucket();
    runIo([service, bucket] {
        return service->versioningStatus(bucket);
    }).then(this, [this, bucket](Result<QString> status) {
        if (status && status.value().isEmpty())
            statusBar()->showMessage(
                tr("Versioning has never been enabled on %1: each object has one version").arg(bucket), 6000);
        else if (status && status.value() == u"Suspended")
            statusBar()->showMessage(tr("Versioning is suspended on %1").arg(bucket), 6000);
    });
}

void MainWindow::browseAsOf()
{
    const Location here = m_active->location();
    if (m_active->isSearchResults()) {
        statusBar()->showMessage(tr("Close the search results first"), 4000);
        return;
    }
    if (!here.isS3() || here.bucket().isEmpty()) {
        statusBar()->showMessage(tr("Point-in-time browsing works inside S3 buckets"), 4000);
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Browse As Of"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* intro = new QLabel(tr("Show this bucket as it was at a point in time, rebuilt from its version "
                                "history (versioned buckets only)."),
                             &dialog);
    intro->setWordWrap(true);
    layout->addWidget(intro);
    auto* form = new QFormLayout;
    auto* when = new QDateTimeEdit(&dialog);
    when->setCalendarPopup(true);
    when->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    const QDateTime current = m_active->listOptions().asOf;
    when->setDateTime(current.isValid() ? current.toLocalTime() : QDateTime::currentDateTime().addDays(-1));
    form->addRow(tr("Date and time:"), when);
    layout->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    QPushButton* now = buttons->addButton(tr("Back to Current"), QDialogButtonBox::ResetRole);
    bool reset = false;
    connect(now, &QPushButton::clicked, &dialog, [&] {
        reset = true;
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted)
        return;
    ListOptions options;
    if (!reset)
        options.asOf = when->dateTime().toUTC();
    m_active->setListOptions(options);
    m_actions.value(QStringLiteral("showVersions"))->setChecked(false);
}

void MainWindow::versionHistory()
{
    const auto current = m_active->currentEntry();
    if (!current || current->isDirectory() || !current->location.isS3()) {
        statusBar()->showMessage(tr("Select an S3 object"), 4000);
        return;
    }
    auto service = S3VersionService::forLocation(*m_registry, current->location);
    if (!service)
        return;
    VersionHistoryDialog dialog(service, current->location, this);
    dialog.setViewer([this](const Entry& version) { m_remote->fetch(version, RemoteFiles::Purpose::View); });
    connect(&dialog, &VersionHistoryDialog::objectChanged, this, [this] {
        const QList<PanelWidget*> panels = allPanels();
        for (PanelWidget* p : panels)
            p->refreshWhenShown();
    });
    dialog.exec();
}

void MainWindow::deleteVersions(const EntryList& versions)
{
    auto service = S3VersionService::forLocation(*m_registry, versions.first().location);
    if (!service)
        return;
    QMessageBox box(
        QMessageBox::Warning, tr("Delete Versions"),
        tr("Permanently delete %n version(s)? This cannot be undone.", nullptr, int(versions.size())),
        QMessageBox::Yes | QMessageBox::Cancel, this);
    box.setDefaultButton(QMessageBox::Cancel);
    if (box.exec() != QMessageBox::Yes)
        return;
    m_active->deselectAll();
    QPointer<PanelWidget> panel = m_active;
    const int n = int(versions.size());
    runIo([service, versions] {
        OperationContext ctx;
        return service->deleteVersions(versions, false, ctx);
    }).then(this, [this, panel, n](const VoidResult& r) {
        if (PanelWidget* p = panel.data())
            p->refresh();
        if (!r)
            showErrorMessage(this, tr("Delete Versions"), r.error());
        else
            statusBar()->showMessage(tr("Deleted %n version(s)", nullptr, n), 4000);
    });
}

void MainWindow::restoreArchive()
{
    const EntryList items = m_active->targetEntries();
    const Location here = m_active->location();
    auto service = S3VersionService::forLocation(*m_registry, here);
    if (items.isEmpty() || !service || here.bucket().isEmpty()) {
        statusBar()->showMessage(tr("Select archived S3 objects or folders"), 4000);
        return;
    }
    const QString what = items.size() == 1 ? QStringLiteral("\"%1\"").arg(items.first().name)
                                           : tr("%n selected item(s)", nullptr, int(items.size()));
    auto ask = [this, service, items, what](const QString& status) {
        RestoreArchiveDialog dialog(what, status, this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        const int days = dialog.days();
        const QString tier = dialog.tier();
        statusBar()->showMessage(tr("Requesting restores…"));
        runIo([service, items, days, tier] {
            OperationContext ctx;
            return service->restoreAll(items, days, tier, ctx);
        }).then(this, [this](const S3VersionService::RestoreReport& report) {
            QString text = tr("Restore requested for %n object(s)", nullptr, report.requested);
            if (report.alreadyAvailable > 0)
                text = tr("%1; %2", "restore summary: requested; skipped")
                           .arg(text, tr("%n not archived, already restored or in progress", nullptr,
                                         report.alreadyAvailable));
            if (report.failures.isEmpty()) {
                statusBar()->showMessage(text, 8000);
                return;
            }
            QStringList lines;
            for (const auto& [item, error] : report.failures) {
                logError(item, error);
                lines.push_back(item + QStringLiteral(": ") + error.toString());
            }
            QMessageBox box(QMessageBox::Warning, tr("Restore from Archive"),
                            text + u'\n' + tr("%n failed.", nullptr, int(report.failures.size())),
                            QMessageBox::Close, this);
            box.setDetailedText(lines.join(u'\n'));
            box.exec();
        });
    };
    auto s3 = std::dynamic_pointer_cast<S3Provider>(m_registry->providerFor(here));
    if (items.size() != 1 || items.first().isDirectory() || !s3) {
        ask({});
        return;
    }
    // One object: show its archive state first (fetched off the GUI thread).
    const Location object = items.first().location;
    runIo([s3, object] { return s3->headObject(object); }).then(this, [ask](Result<Entry> head) {
        ask(head ? RestoreStatus::fromEntry(head.value()).describe() : QString());
    });
}

void MainWindow::incompleteUploads()
{
    const Location here = m_active->location();
    auto service = S3VersionService::forLocation(*m_registry, here);
    if (!service || here.bucket().isEmpty()) {
        statusBar()->showMessage(tr("Open an S3 bucket first"), 4000);
        return;
    }
    MultipartUploadsDialog dialog(service, here.bucket(), here.asDirectory().key(), this);
    dialog.exec();
}

void MainWindow::createBucket()
{
    const Location here = m_active->location();
    if (!here.isS3() || here.connectionId().isEmpty()) {
        statusBar()->showMessage(tr("Open an S3 connection first"), 4000);
        return;
    }
    const QString connection = here.connectionId();
    auto service = S3BucketService::forLocation(*m_registry, Location::s3(connection));
    if (!service)
        return;
    CreateBucketDialog dialog(service->isAws(), service->provider().session().profile().region, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const NewBucket spec = dialog.spec();
    statusBar()->showMessage(tr("Creating bucket %1…").arg(spec.name));
    runIo([service, spec] {
        return service->createBucket(spec);
    }).then(this, [this, spec, connection](const VoidResult& result) {
        if (!result) {
            statusBar()->clearMessage();
            showErrorMessage(this, tr("New Bucket"),
                             tr("Could not create %1: %2").arg(spec.name, result.error().message),
                             result.error());
            return;
        }
        statusBar()->showMessage(tr("Created bucket %1").arg(spec.name), 5000);
        if (m_active->location() == Location::s3(connection))
            m_active->selectLocationWhenLoaded(Location::s3(connection, spec.name));
        bucketListChanged(connection);
    });
}

void MainWindow::bucketProperties()
{
    Location bucket;
    if (const auto current = m_active->currentEntry(); current && current->type == Entry::Type::Bucket)
        bucket = current->location;
    else if (m_active->location().isS3() && !m_active->location().bucket().isEmpty())
        bucket = Location::s3(m_active->location().connectionId(), m_active->location().bucket());
    auto service = bucket.isValid() ? S3BucketService::forLocation(*m_registry, bucket) : nullptr;
    if (!service) {
        statusBar()->showMessage(tr("Select a bucket or open one"), 4000);
        return;
    }
    BucketPropertiesDialog dialog(service, bucket.bucket(), this);
    connect(&dialog, &BucketPropertiesDialog::bucketChanged, this, [this, bucket] {
        const QList<PanelWidget*> panels = allPanels();
        for (PanelWidget* p : panels) {
            if (bucket.isAncestorOf(p->location()) || p->location() == bucket)
                p->refreshWhenShown();
        }
    });
    dialog.exec();
}

void MainWindow::deleteBucket(const Entry& entry)
{
    const Location bucket = entry.location;
    auto service = S3BucketService::forLocation(*m_registry, bucket);
    if (!service)
        return;
    const QString& name = bucket.bucket();
    const QString connection = bucket.connectionId();
    statusBar()->showMessage(tr("Checking the contents of %1…").arg(name));
    runIo([service, name] {
        return service->contents(name);
    }).then(this, [this, service, name, connection](Result<S3BucketService::Contents> contents) {
        statusBar()->clearMessage();
        if (!contents) {
            showErrorMessage(this, tr("Delete Bucket"), contents.error());
            return;
        }
        DeleteBucketDialog dialog(name, contents.value(), this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        const bool emptyFirst = dialog.emptyFirst();
        const bool bypass = dialog.bypassGovernance();

        auto* progress =
            new QProgressDialog(tr("Deleting the contents of %1…").arg(name), tr("Cancel"), 0, 0, this);
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(300);
        auto ctx = std::make_shared<OperationContext>();
        QPointer<QProgressDialog> guard(progress);
        ctx->setProgressHandler([guard](qint64 done, qint64) {
            QMetaObject::invokeMethod(
                guard.data(),
                [guard, done] {
                    if (guard)
                        guard->setLabelText(
                            tr("Deleted %Ln item(s)…", nullptr, int(qMin<qint64>(done, INT_MAX))));
                },
                Qt::QueuedConnection);
        });
        connect(progress, &QProgressDialog::canceled, this, [ctx] { ctx->cancel(); });
        struct Outcome
        {
            S3BucketService::EmptyReport report;
            VoidResult deleted;
        };
        runIo([service, name, emptyFirst, bypass, ctx] {
            Outcome out;
            if (emptyFirst) {
                out.report = service->emptyBucket(name, bypass, *ctx);
                if (!out.report.ok()) {
                    out.deleted =
                        out.report.error ? *out.report.error : Error::make(ErrorCode::NotEmpty, QString());
                    return out;
                }
            }
            out.deleted = service->deleteBucket(name);
            return out;
        }).then(this, [this, progress, name, connection](const Outcome& out) {
            progress->reset();
            progress->deleteLater();
            if (out.deleted) {
                statusBar()->showMessage(tr("Deleted bucket %1").arg(name), 5000);
                bucketListChanged(connection, name);
                return;
            }
            bucketListChanged(connection);
            if (out.deleted.error().isCancelled()) {
                statusBar()->showMessage(
                    tr("Cancelled; %n item(s) were deleted already", nullptr, int(out.report.deleted)), 6000);
                return;
            }
            QString text = tr("Could not delete the bucket %1.").arg(name);
            if (out.report.deleted > 0 || out.report.uploadsAborted > 0)
                text += u'\n' +
                        tr("%1 and %2 before the error.", "deleting a bucket: items deleted, uploads aborted")
                            .arg(tr("%n item(s) deleted", nullptr, int(out.report.deleted)),
                                 tr("%n upload(s) aborted", nullptr, out.report.uploadsAborted));
            if (!out.report.failures.isEmpty())
                text += u'\n' + tr("%n item(s) could not be deleted (retention, legal hold or permissions).",
                                   nullptr, int(out.report.failures.size()));
            if (out.report.failures.isEmpty()) {
                showErrorMessage(this, tr("Delete Bucket"), text, out.deleted.error());
                return;
            }
            for (const QString& failure : out.report.failures.mid(0, 200))
                qCWarning(lcUi).noquote() << "Delete bucket" << name << ":" << failure;
            QMessageBox box(QMessageBox::Warning, tr("Delete Bucket"), text, QMessageBox::Close, this);
            if (!out.report.failures.isEmpty())
                box.setDetailedText(out.report.failures.mid(0, 200).join(u'\n'));
            box.exec();
        });
    });
}

void MainWindow::bucketListChanged(const QString& connectionId, const QString& removedBucket)
{
    const Location list = Location::s3(connectionId);
    const QList<PanelWidget*> panels = allPanels();
    for (PanelWidget* p : panels) {
        const Location here = p->location();
        if (!removedBucket.isEmpty() && here.isS3() && here.connectionId() == connectionId &&
            here.bucket() == removedBucket)
            p->setLocation(list);
        else if (here == list)
            p->refreshWhenShown();
    }
}

void MainWindow::shareLink()
{
    const auto current = m_active->currentEntry();
    if (!current || current->isDirectory() || !current->location.isS3()) {
        statusBar()->showMessage(tr("Select an S3 object to share"), 4000);
        return;
    }
    auto service = S3ObjectService::forLocation(*m_registry, current->location);
    if (!service)
        return;
    PresignDialog dialog(service, current->location, this);
    dialog.exec();
}

void MainWindow::showContextMenu(PanelWidget* panel, const QPoint& globalPos)
{
    setActivePanel(panel);
    updateActionStates();
    const auto current = panel->currentEntry();
    const bool s3 = panel->location().isS3() && !panel->location().bucket().isEmpty();
    QMenu menu(this);
    if (current) {
        menu.addAction(current->isDirectory() ? tr("Open") : tr("Open with Default Application"), this,
                       [this, panel] {
                           if (auto c = panel->currentEntry()) {
                               if (c->isDirectory())
                                   panel->setLocation(c->location);
                               else
                                   openEntry(*c);
                           }
                       });
        if (current->isDirectory())
            menu.addAction(m_actions.value(QStringLiteral("openInNewTab")));
        if (!current->isDirectory()) {
            menu.addAction(m_actions.value(QStringLiteral("view")));
            menu.addAction(m_actions.value(QStringLiteral("edit")));
        }
        menu.addSeparator();
        menu.addAction(m_actions.value(QStringLiteral("copy")));
        menu.addAction(m_actions.value(QStringLiteral("move")));
        menu.addAction(m_actions.value(QStringLiteral("rename")));
        menu.addAction(m_actions.value(QStringLiteral("delete")));
    }
    menu.addSeparator();
    if (panel->location().isS3Connection()) {
        menu.addAction(m_actions.value(QStringLiteral("newBucket")));
        if (current && current->type == Entry::Type::Bucket)
            menu.addAction(m_actions.value(QStringLiteral("bucketProperties")));
    } else {
        menu.addAction(m_actions.value(QStringLiteral("mkdir")));
    }
    menu.addSeparator();
    menu.addAction(m_actions.value(QStringLiteral("copyLocation")));
    if (s3) {
        menu.addAction(m_actions.value(QStringLiteral("copyS3Uri")));
        menu.addAction(m_actions.value(QStringLiteral("copyUrl")));
        if (current && !current->isDirectory())
            menu.addAction(m_actions.value(QStringLiteral("shareLink")));
        if (m_connections) {
            auto profile = m_connections->profile(panel->location().connectionId());
            if (profile && profile->endpoint.isEmpty())
                menu.addAction(m_actions.value(QStringLiteral("copyArn")));
        }
    }
    menu.addSeparator();
    if (current && (current->type == Entry::Type::Directory || current->type == Entry::Type::Bucket))
        menu.addAction(tr("Calculate Si&ze"), this, [panel] { panel->calculateFolderSizes(false); });
    menu.addAction(m_actions.value(QStringLiteral("refresh")));
    if (s3 && current) {
        menu.addAction(m_actions.value(QStringLiteral("editObjects")));
        if (!current->isDirectory())
            menu.addAction(m_actions.value(QStringLiteral("versionHistory")));
        if (isArchiveStorageClass(current->storageClass) || current->isDirectory())
            menu.addAction(m_actions.value(QStringLiteral("restoreArchive")));
        if (panel->showsVersions() && !current->versionId.isEmpty() && !current->isLatest &&
            !current->isDeleteMarker) {
            menu.addAction(tr("Make This Version Current"), this, [this, version = *current, panel] {
                auto service = S3VersionService::forLocation(*m_registry, version.location);
                runIo([service, version] {
                    OperationContext ctx;
                    return service->restoreVersion(version.location, version.versionId, ctx);
                }).then(this, [this, guard = QPointer<PanelWidget>(panel)](const VoidResult& r) {
                    if (PanelWidget* p = guard.data())
                        p->refresh();
                    if (!r)
                        showErrorMessage(this, tr("Restore Version"), r.error());
                });
            });
        }
        if (current->isDeleteMarker && current->isLatest) {
            const Location location = current->location;
            menu.addAction(tr("Undelete"), this, [this, location, panel] {
                auto service = S3VersionService::forLocation(*m_registry, location);
                runIo([service, location] {
                    OperationContext ctx;
                    return service->undelete(location, ctx);
                }).then(this, [this, guard = QPointer<PanelWidget>(panel)](const VoidResult& r) {
                    if (PanelWidget* p = guard.data())
                        p->refresh();
                    if (!r)
                        showErrorMessage(this, tr("Undelete"), r.error());
                });
            });
        }
    }

    menu.addAction(m_actions.value(QStringLiteral("properties")));
    menu.exec(globalPos);
}

void MainWindow::copyLines(const QStringList& lines)
{
    QStringList nonEmpty;
    for (const QString& l : lines) {
        if (!l.isEmpty())
            nonEmpty.push_back(l);
    }
    if (nonEmpty.isEmpty()) {
        statusBar()->showMessage(tr("Nothing to copy"), 3000);
        return;
    }
    QApplication::clipboard()->setText(nonEmpty.join(u'\n'));
    statusBar()->showMessage(tr("Copied %n line(s) to the clipboard", nullptr, int(nonEmpty.size())), 3000);
}

void MainWindow::copyS3Uri()
{
    QStringList lines;
    const EntryList entries = m_active->targetEntries();
    for (const Entry& e : entries)
        lines.push_back(s3urls::s3Uri(e.location));
    copyLines(lines);
}

void MainWindow::copyObjectUrl()
{
    QStringList lines;
    const EntryList entries = m_active->targetEntries();
    for (const Entry& e : entries) {
        if (!m_connections || !e.location.isS3())
            continue;
        if (auto profile = m_connections->profile(e.location.connectionId()))
            lines.push_back(s3urls::objectUrl(e.location, *profile, e.region));
    }
    copyLines(lines);
}

void MainWindow::copyArn()
{
    QStringList lines;
    const EntryList entries = m_active->targetEntries();
    for (const Entry& e : entries) {
        if (!m_connections || !e.location.isS3())
            continue;
        if (auto profile = m_connections->profile(e.location.connectionId()))
            lines.push_back(s3urls::arn(e.location, *profile));
    }
    copyLines(lines);
}

// ---------------------------------------------------------------------------
// Help, state
// ---------------------------------------------------------------------------

void MainWindow::populateConnectionsMenu(QMenu* menu)
{
    menu->clear();
    menu->addAction(m_actions.value(QStringLiteral("connections")));
    if (!m_connections)
        return;
    const QList<ConnectionProfile> profiles = m_connections->profiles();
    if (!profiles.isEmpty())
        menu->addSeparator();
    for (const ConnectionProfile& p : profiles) {
        menu->addAction(QIcon(QStringLiteral(":/icons/cloud.svg")), p.name, this,
                        [this, id = p.id] { m_active->setLocation(Location::s3(id)); });
    }
}

void MainWindow::manageConnections()
{
    if (!m_connections)
        return;
    ConnectionDialog dialog(m_connections, this);
    const Location here = m_active->location();
    if (here.isS3() && !here.connectionId().isEmpty())
        dialog.selectProfile(here.connectionId());
    if (dialog.exec() == QDialog::Accepted && !dialog.openRequestedId().isEmpty())
        m_active->setLocation(Location::s3(dialog.openRequestedId()));
}

void MainWindow::showShortcuts()
{
    QList<ShortcutsDialog::Command> commands;
    for (const QAction* a : std::as_const(m_actionOrder)) {
        QString text = a->text();
        text.remove(u'&');
        text.remove(QStringLiteral("…"));
        commands.push_back({a->objectName(), text, m_actionMenus.value(a->objectName()), a->icon(),
                            m_defaultShortcuts.value(a->objectName())});
    }
    const QList<ShortcutsDialog::FixedKey> fixed = {
        {tr("Tab"), tr("Switch panel")},
        {tr("Left / Right"), tr("Activate the left / right panel")},
        {tr("Enter / Backspace"), tr("Open / parent folder")},
        {tr("Insert / Space"),
         tr("Toggle selection (and move down) / toggle selection and calculate the size of a folder")},
        {tr("Arrows"), tr("Move the selection")},
        {tr("Shift+Arrows"), tr("Extend selection")},
        {tr("Type letters"), tr("Jump to name")},
    };
    ShortcutsDialog dialog(commands, currentShortcuts(), fixed, this);
    if (dialog.exec() == QDialog::Accepted)
        setShortcuts(dialog.shortcuts());
}

void MainWindow::startUpdateChecks()
{
    if (!m_updates)
        return;
    // Not during startup itself; then every few hours, so a window left open for weeks still
    // checks. checkIfDue() keeps it to once a week (and does nothing while disabled).
    QTimer::singleShot(std::chrono::seconds(15), m_updates, &UpdateChecker::checkIfDue);
    auto* timer = new QTimer(this);
    timer->setInterval(std::chrono::hours(6));
    connect(timer, &QTimer::timeout, m_updates, &UpdateChecker::checkIfDue);
    timer->start();
}

void MainWindow::checkForUpdates()
{
    if (m_updates)
        m_updates->check(false);
}

void MainWindow::updateChecked(const updates::Release& latest, bool automatic)
{
    const QVersionNumber current = updates::currentVersion();
    if (latest.version <= current) {
        if (!automatic)
            QMessageBox::information(this, tr("Check for Updates"),
                                     tr("You have the latest version of S3 File Manager (%1).").arg(current.toString()));
        return;
    }
    qCInfo(lcUi).noquote() << "S3 File Manager" << latest.version.toString() << "is available:" << latest.page.toString();
    // Not modal: an automatic check must not get in the way of what the user is doing.
    if (m_updateBox)
        m_updateBox->close();
    auto* box = new QMessageBox(QMessageBox::Information, tr("Update Available"),
                                tr("S3 File Manager %1 is available. You have version %2.")
                                    .arg(latest.version.toString(), current.toString()),
                                QMessageBox::Close, this);
    box->setObjectName(QStringLiteral("updateAvailable"));
    box->setInformativeText(tr("Download it from the release page and install it over the current version."));
    QPushButton* open = box->addButton(tr("Open Release Page"), QMessageBox::AcceptRole);
    open->setObjectName(QStringLiteral("openReleasePage"));
    connect(open, &QPushButton::clicked, this, [page = latest.page] { QDesktopServices::openUrl(page); });
    box->setDefaultButton(open);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setModal(false);
    m_updateBox = box;
    box->show();
}

void MainWindow::updateCheckFailed(const Error& error, bool automatic)
{
    if (automatic) // logged by the checker; tried again later
        return;
    showErrorMessage(this, tr("Check for Updates"), error);
}

void MainWindow::showAbout()
{
    QMessageBox::about(this, tr("About S3 File Manager"),
                       tr("<h3>S3 File Manager %1</h3>"
                          "<p>Dual-panel file manager for Amazon S3 and S3-compatible storage.</p>"
                          "<p>Built with Qt %2 and the AWS SDK for C++.</p>"
                          "<p>MIT License</p>")
                           .arg(QApplication::applicationVersion(), QString::fromLatin1(qVersion())));
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (m_remote->hasPendingChanges() &&
        QMessageBox::question(this, tr("Unsaved Remote Edits"),
                              tr("Some edited files have changes that were not uploaded. Quit anyway?")) !=
            QMessageBox::Yes) {
        event->ignore();
        return;
    }
    if (const int active = m_transfers->activeCount(); active > 0) {
        const QString question =
            m_transfers->store()
                ? tr("%n transfer(s) still running. Quit and continue them next time?", nullptr, active)
                : tr("%n transfer(s) still running. Quit and abandon them?", nullptr, active);
        if (QMessageBox::question(this, tr("Transfers Running"), question) != QMessageBox::Yes) {
            event->ignore();
            return;
        }
    }
    m_transfers->shutdown();
    saveWindowState();
    QMainWindow::closeEvent(event);
}

void MainWindow::restoreWindowState()
{
    QSettings settings;
    restoreGeometry(settings.value(QStringLiteral("mainWindow/geometry")).toByteArray());
    restoreState(settings.value(QStringLiteral("mainWindow/state")).toByteArray());
    m_splitter->restoreState(settings.value(QStringLiteral("mainWindow/splitter")).toByteArray());
    m_splitter->setHandleWidth(4); // after restoreState(), which also restores the saved handle width
    const bool hidden = settings.value(QStringLiteral("view/showHidden"), false).toBool();
    m_actions.value(QStringLiteral("showHidden"))->setChecked(hidden);
    m_left->setShowHidden(hidden);
    m_right->setShowHidden(hidden);
    const bool keyBar = settings.value(QStringLiteral("view/functionKeyBar"), false).toBool();
    m_actions.value(QStringLiteral("showFunctionKeyBar"))->setChecked(keyBar);
    setFunctionKeyBarVisible(keyBar);
    settings.beginGroup(QStringLiteral("panels/left"));
    m_leftTabs->restoreState(settings);
    settings.endGroup();
    settings.beginGroup(QStringLiteral("panels/right"));
    m_rightTabs->restoreState(settings);
    settings.endGroup();
    setActivePanel(settings.value(QStringLiteral("panels/active")).toString() == u"right" ? m_right : m_left);
}

void MainWindow::saveWindowState() const
{
    QSettings settings;
    settings.setValue(QStringLiteral("mainWindow/geometry"), saveGeometry());
    settings.setValue(QStringLiteral("mainWindow/state"), saveState());
    settings.setValue(QStringLiteral("mainWindow/splitter"), m_splitter->saveState());
    settings.setValue(QStringLiteral("view/showHidden"), m_left->showHidden());
    settings.setValue(QStringLiteral("view/functionKeyBar"),
                      m_actions.value(QStringLiteral("showFunctionKeyBar"))->isChecked());
    settings.setValue(QStringLiteral("panels/active"),
                      m_active == m_right ? QStringLiteral("right") : QStringLiteral("left"));
    settings.beginGroup(QStringLiteral("panels/left"));
    m_leftTabs->saveState(settings);
    settings.endGroup();
    settings.beginGroup(QStringLiteral("panels/right"));
    m_rightTabs->saveState(settings);
    settings.endGroup();
}

} // namespace s3fm
