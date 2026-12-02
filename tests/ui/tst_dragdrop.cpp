// Drag and drop (task 10.7): drag data for local and S3 selections, the export of S3 items
// for other applications (temporary download, kept only when used, size limit), which drops
// a panel accepts and where they go, and the main window's Copy/Move dialog after a drop.

#include "common/MemoryProvider.h"
#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "models/EntrySortProxy.h"
#include "providers/local/LocalProvider.h"
#include "transfer/TransferJob.h"
#include "ui/dialogs/TargetDialog.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/panel/EntryMimeData.h"
#include "ui/panel/PanelView.h"
#include "ui/panel/PanelWidget.h"

#include <type_traits>

#include <QApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QDropEvent>
#include <QFile>
#include <QMimeData>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <functional>

using namespace s3fm;
using test::MemoryProvider;

namespace {

void writeFile(const QString& path, const QByteArray& data)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

QByteArray readFile(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
}

} // namespace

class TestDragDrop : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    ProviderRegistry m_registry;
    std::shared_ptr<MemoryProvider> m_s3;

    QString root() const { return m_tmp.path() + QStringLiteral("/root"); }

    static bool waitIdle(PanelWidget& panel)
    {
        return QTest::qWaitFor([&] { return !panel.model()->isLoading(); }, 10000);
    }

    static QModelIndex rowOf(PanelWidget& panel, const QString& name)
    {
        for (int r = 0; r < panel.proxy()->rowCount(); ++r) {
            const QModelIndex idx = panel.proxy()->index(r, 0);
            if (idx.data().toString() == name)
                return idx;
        }
        return {};
    }

    static void select(PanelWidget& panel, const QStringList& names)
    {
        panel.deselectAll();
        for (const QString& name : names) {
            const QModelIndex idx = rowOf(panel, name);
            QVERIFY2(idx.isValid(), qPrintable(name));
            panel.view()->selectionModel()->select(idx, QItemSelectionModel::Select | QItemSelectionModel::Rows);
            panel.view()->selectionModel()->setCurrentIndex(idx, QItemSelectionModel::NoUpdate);
        }
    }

    // Calls `handle` with the next modal dialog (polls: the dialog runs its own event loop).
    void whenModal(const std::function<void(QWidget*)>& handle)
    {
        auto* timer = new QTimer(this);
        timer->setInterval(20);
        connect(timer, &QTimer::timeout, this, [timer, handle] {
            if (QWidget* w = QApplication::activeModalWidget()) {
                timer->deleteLater();
                timer->stop();
                handle(w);
            }
        });
        timer->start();
    }

    // Newer Qt adds QPointF constructors to QDragEnterEvent/QDragMoveEvent and deprecates the
    // QPoint ones; older Qt (e.g. 6.8) only has QPoint. Use whichever this Qt provides.
    template <typename Event, typename... Args>
    static Event makeDragEvent(QPointF pos, Args... args)
    {
        if constexpr (std::is_constructible_v<Event, QPointF, Args...>)
            return Event(pos, args...);
        else
            return Event(pos.toPoint(), args...);
    }

    // Drag enter + move + drop at `index` (invalid: below the last row) of `panel`'s view.
    static Qt::DropAction dropOn(PanelWidget& panel, const QModelIndex& index, const QMimeData* mime,
                                 Qt::KeyboardModifiers mods = Qt::NoModifier, bool drop = true,
                                 Qt::DropActions possible = Qt::CopyAction | Qt::MoveAction)
    {
        QWidget* viewport = panel.view()->viewport();
        const QPointF pos = index.isValid() ? QPointF(panel.view()->visualRect(index).center())
                                            : QPointF(viewport->width() / 2.0, viewport->height() - 3.0);
        auto enter = makeDragEvent<QDragEnterEvent>(pos, possible, mime, Qt::LeftButton, mods);
        QCoreApplication::sendEvent(viewport, &enter);
        auto move = makeDragEvent<QDragMoveEvent>(pos, possible, mime, Qt::LeftButton, mods);
        QCoreApplication::sendEvent(viewport, &move);
        if (!move.isAccepted()) {
            QDragLeaveEvent leave;
            QCoreApplication::sendEvent(viewport, &leave);
            return Qt::IgnoreAction;
        }
        const Qt::DropAction action = move.dropAction();
        if (drop) {
            QDropEvent dropEvent(pos, possible, mime, Qt::LeftButton, mods);
            QCoreApplication::sendEvent(viewport, &dropEvent);
        } else {
            QDragLeaveEvent leave;
            QCoreApplication::sendEvent(viewport, &leave);
        }
        return action;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_tmp.isValid());
        QStandardPaths::setTestModeEnabled(true);
        qRegisterMetaType<TransferJob*>();
        qRegisterMetaType<EntryList>();
        qRegisterMetaType<Location>();
        QCoreApplication::setOrganizationName(QStringLiteral("s3fm-tests"));
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        m_s3 = std::make_shared<MemoryProvider>(QStringLiteral("mem"));
        m_s3->addBucket(QStringLiteral("b"));
        m_s3->addBucket(QStringLiteral("other"));
        m_s3->put(QStringLiteral("b"), QStringLiteral("hello.txt"), "hello");
        m_s3->put(QStringLiteral("b"), QStringLiteral("docs/a.txt"), "aaa");
        m_s3->put(QStringLiteral("b"), QStringLiteral("docs/sub/b.txt"), "bb");
        m_registry.setS3Factory([this](const QString& id) -> std::shared_ptr<Provider> {
            return id == u"mem" ? m_s3 : nullptr;
        });
    }

    void init()
    {
        QDir(root()).removeRecursively();
        writeFile(root() + QStringLiteral("/one.txt"), "1");
        writeFile(root() + QStringLiteral("/two.txt"), "22");
        writeFile(root() + QStringLiteral("/dir/inner.txt"), "in");
        writeFile(root() + QStringLiteral("/target/.keep"), "");
        EntryMimeData::setMaxExportBytes(1024LL * 1024 * 1024);
    }

    void localDragData()
    {
        PanelWidget panel(&m_registry);
        panel.setLocation(Location::local(root()));
        QVERIFY(waitIdle(panel));
        select(panel, {QStringLiteral("one.txt"), QStringLiteral("dir")});
        Qt::DropActions actions;
        std::unique_ptr<QMimeData> mime(panel.createDragData(&actions));
        QVERIFY(mime);
        QCOMPARE(actions, Qt::CopyAction | Qt::MoveAction);
        auto* ours = qobject_cast<EntryMimeData*>(mime.get());
        QVERIFY(ours);
        QVERIFY(!ours->isRemote());
        QCOMPARE(ours->sourceDir(), Location::local(root()));
        QCOMPARE(ours->entries().size(), 2);
        QVERIFY(mime->hasFormat(EntryMimeData::entriesFormat()));
        QCOMPARE(mime->data(EntryMimeData::entriesFormat()), QByteArray::number(QCoreApplication::applicationPid()));
        // Other applications get the files themselves.
        QSet<QString> urls;
        for (const QUrl& url : mime->urls())
            urls.insert(url.toLocalFile());
        QCOMPARE(urls, (QSet<QString>{root() + QStringLiteral("/one.txt"), root() + QStringLiteral("/dir")}));
        QVERIFY(mime->text().contains(QDir::toNativeSeparators(root() + QStringLiteral("/one.txt"))));
        QVERIFY(ours->exportDir().isEmpty());

        // ".." alone gives nothing to drag.
        panel.deselectAll();
        panel.view()->selectionModel()->setCurrentIndex(rowOf(panel, QStringLiteral("..")),
                                                        QItemSelectionModel::NoUpdate);
        QVERIFY(!panel.createDragData(&actions));
        // The parent row cannot start a drag; other rows can.
        QVERIFY(!(panel.proxy()->flags(rowOf(panel, QStringLiteral(".."))) & Qt::ItemIsDragEnabled));
        QVERIFY(panel.proxy()->flags(rowOf(panel, QStringLiteral("one.txt"))) & Qt::ItemIsDragEnabled);
    }

    void s3ExportOnRequest()
    {
        PanelWidget panel(&m_registry);
        panel.setLocation(m_s3->loc(QStringLiteral("b")));
        QVERIFY(waitIdle(panel));
        select(panel, {QStringLiteral("hello.txt"), QStringLiteral("docs")});
        std::unique_ptr<QMimeData> mime(panel.createDragData(nullptr));
        auto* ours = qobject_cast<EntryMimeData*>(mime.get());
        QVERIFY(ours);
        QVERIFY(ours->isRemote());
        QVERIFY(mime->hasUrls());
        QVERIFY(mime->formats().contains(QStringLiteral("text/plain")));
        QCOMPARE(mime->text(), QStringLiteral("s3://b/docs/\ns3://b/hello.txt"));
        // Nothing is downloaded until someone asks for the files.
        QVERIFY(ours->exportDir().isEmpty());
        QVERIFY(!ours->exportRequested());

        const QList<QUrl> urls = mime->urls();
        QVERIFY(ours->exportRequested());
        QCOMPARE(urls.size(), 2);
        const QString dir = ours->exportDir();
        QVERIFY(dir.startsWith(QDir::tempPath()));
        QCOMPARE(QFileInfo(dir).absolutePath().section(u'/', -1).left(10), QStringLiteral("s3fm-drag-"));
#ifndef Q_OS_WIN
        // The private folder is readable by the user only. (On Windows that comes from the
        // per-user temp folder's ACLs, which QFile::permissions() does not report.)
        QCOMPARE(QFile::permissions(QFileInfo(dir).absolutePath()) & (QFile::ReadOther | QFile::ReadGroup),
                 QFileDevice::Permissions());
#endif
        QCOMPARE(urls.at(0).toLocalFile(), dir + QStringLiteral("/docs"));
        QCOMPARE(readFile(dir + QStringLiteral("/docs/sub/b.txt")), QByteArray("bb"));
        QCOMPARE(readFile(dir + QStringLiteral("/hello.txt")), QByteArray("hello"));
        // Asking again does not download again.
        QCOMPARE(mime->urls(), urls);
        // Used: the files stay after the drag (the other application may still be copying).
        ours->dragFinished();
        mime.reset();
        QTest::qWait(50);
        QVERIFY(QFile::exists(dir + QStringLiteral("/hello.txt")));
        QVERIFY(ours == nullptr || true);
    }

    void s3ExportUnusedIsRemoved()
    {
        PanelWidget panel(&m_registry);
        panel.setLocation(m_s3->loc(QStringLiteral("b")));
        QVERIFY(waitIdle(panel));
        select(panel, {QStringLiteral("docs")});
        std::unique_ptr<QMimeData> mime(panel.createDragData(nullptr));
        auto* ours = qobject_cast<EntryMimeData*>(mime.get());
        // The drag left the window (download starts), then came back and was dropped inside.
        ours->startExport();
        const QString dir = ours->exportDir();
        QVERIFY(!dir.isEmpty());
        ours->dragFinished();
        mime.reset();
        QVERIFY(QTest::qWaitFor([&] { return !QFileInfo::exists(dir); }, 5000));
    }

    void s3ExportTooLarge()
    {
        EntryMimeData::setMaxExportBytes(4);
        PanelWidget panel(&m_registry);
        panel.setLocation(m_s3->loc(QStringLiteral("b")));
        QVERIFY(waitIdle(panel));
        select(panel, {QStringLiteral("hello.txt")});
        std::unique_ptr<QMimeData> mime(panel.createDragData(nullptr));
        auto* ours = qobject_cast<EntryMimeData*>(mime.get());
        QVERIFY(mime->urls().isEmpty());
        QVERIFY2(ours->exportError().contains(QStringLiteral("local folder")), qPrintable(ours->exportError()));
        const QString dir = ours->exportDir();
        ours->dragFinished();
        QVERIFY(QTest::qWaitFor([&] { return !QFileInfo::exists(dir); }, 5000));

        // The panel reports the failure when its drag ends.
        QSignalSpy failed(&panel, &PanelWidget::dragExportFailed);
        Q_EMIT panel.view()->dragFinished(mime.get(), Qt::CopyAction);
        QCOMPARE(failed.count(), 1);
    }

    void dropTargets()
    {
        PanelWidget panel(&m_registry);
        panel.setLocation(Location::local(root()));
        QVERIFY(waitIdle(panel));
        select(panel, {QStringLiteral("one.txt"), QStringLiteral("dir")});
        std::unique_ptr<QMimeData> mime(panel.createDragData(nullptr));

        // Onto the same folder: nothing to do.
        QCOMPARE(dropOn(panel, {}, mime.get(), Qt::NoModifier, false), Qt::IgnoreAction);
        QCOMPARE(dropOn(panel, rowOf(panel, QStringLiteral("two.txt")), mime.get(), Qt::NoModifier, false),
                 Qt::IgnoreAction);
        // Onto a dragged folder: into itself.
        QCOMPARE(dropOn(panel, rowOf(panel, QStringLiteral("dir")), mime.get(), Qt::NoModifier, false),
                 Qt::IgnoreAction);
        // Onto another folder row: copy, or move with Shift; the row is outlined meanwhile.
        bool highlight = false;
        QCOMPARE(panel.checkDrop(mime.get(), rowOf(panel, QStringLiteral("target")), Qt::CopyAction | Qt::MoveAction,
                                 Qt::CopyAction, &highlight),
                 Qt::CopyAction);
        QVERIFY(highlight);
        QCOMPARE(panel.checkDrop(mime.get(), rowOf(panel, QStringLiteral("target")), Qt::CopyAction | Qt::MoveAction,
                                 Qt::MoveAction, &highlight),
                 Qt::MoveAction);
        QCOMPARE(panel.checkDrop(mime.get(), rowOf(panel, QStringLiteral("target")), Qt::CopyAction,
                                 Qt::MoveAction, &highlight),
                 Qt::CopyAction);
        QCOMPARE(panel.dropTargetAt(rowOf(panel, QStringLiteral("target"))),
                 Location::local(root() + QStringLiteral("/target")).asDirectory());

        QSignalSpy requested(&panel, &PanelWidget::dropRequested);
        QCOMPARE(dropOn(panel, rowOf(panel, QStringLiteral("target")), mime.get(), Qt::ShiftModifier),
                 Qt::MoveAction);
        QVERIFY(!panel.view()->dropTargetIndex().isValid()); // outline gone after the drop
        QVERIFY(requested.wait(2000));
        const auto args = requested.takeFirst();
        QCOMPARE(args.at(0).value<EntryList>().size(), 2);
        QCOMPARE(args.at(1).value<Location>(), Location::local(root()));
        QCOMPARE(args.at(2).value<Location>(), Location::local(root() + QStringLiteral("/target")).asDirectory());
        QCOMPARE(args.at(3).toBool(), true);

        // From another panel showing a different folder: its own folder is the target.
        PanelWidget other(&m_registry);
        other.setLocation(Location::local(root() + QStringLiteral("/target")));
        QVERIFY(waitIdle(other));
        QSignalSpy otherRequested(&other, &PanelWidget::dropRequested);
        QCOMPARE(dropOn(other, {}, mime.get()), Qt::CopyAction);
        QVERIFY(otherRequested.wait(2000));
        QCOMPARE(otherRequested.takeFirst().at(2).value<Location>(),
                 Location::local(root() + QStringLiteral("/target")).asDirectory());
        // ".." is the parent folder.
        QCOMPARE(other.dropTargetAt(rowOf(other, QStringLiteral(".."))), Location::local(root()).asDirectory());

        // S3: the bucket list only takes drops onto a bucket.
        PanelWidget buckets(&m_registry);
        buckets.setLocation(Location::s3(QStringLiteral("mem")));
        QVERIFY(waitIdle(buckets));
        QCOMPARE(dropOn(buckets, {}, mime.get(), Qt::NoModifier, false), Qt::IgnoreAction);
        QCOMPARE(dropOn(buckets, rowOf(buckets, QStringLiteral("other")), mime.get(), Qt::NoModifier, false),
                 Qt::CopyAction);

        // Search results only take drops onto folder rows.
        SearchCriteria c;
        c.pattern = QStringLiteral("*");
        other.setLocation(Location::local(root()));
        QVERIFY(waitIdle(other));
        other.startSearch(Location::local(root()), c);
        QVERIFY(QTest::qWaitFor([&] { return !other.isSearching(); }, 5000));
        QVERIFY(!other.dropTargetAt({}).isValid());
        QVERIFY(other.dropTargetAt(rowOf(other, QStringLiteral("target"))).isValid());

        // Anything without files or our entries is refused.
        QMimeData text;
        text.setText(QStringLiteral("hello"));
        QCOMPARE(dropOn(panel, rowOf(panel, QStringLiteral("target")), &text, Qt::NoModifier, false),
                 Qt::IgnoreAction);
    }

    void dropFromDesktop()
    {
        // Files dragged from a desktop file manager: plain file:// URLs.
        writeFile(m_tmp.path() + QStringLiteral("/desktop/photo.png"), "png");
        writeFile(m_tmp.path() + QStringLiteral("/desktop/album/x.png"), "x");
        QMimeData mime;
        mime.setUrls({QUrl::fromLocalFile(m_tmp.path() + QStringLiteral("/desktop/photo.png")),
                      QUrl::fromLocalFile(m_tmp.path() + QStringLiteral("/desktop/album")),
                      QUrl(QStringLiteral("https://example.com/x.png")),
                      QUrl::fromLocalFile(m_tmp.path() + QStringLiteral("/desktop/missing"))});

        PanelWidget panel(&m_registry);
        panel.setLocation(m_s3->loc(QStringLiteral("b")));
        QVERIFY(waitIdle(panel));
        QSignalSpy requested(&panel, &PanelWidget::dropRequested);
        QCOMPARE(dropOn(panel, rowOf(panel, QStringLiteral("docs")), &mime), Qt::CopyAction);
        QVERIFY(requested.wait(2000));
        const auto args = requested.takeFirst();
        const EntryList sources = args.at(0).value<EntryList>();
        QCOMPARE(sources.size(), 2); // the web URL and the missing file are left out
        QCOMPARE(sources.at(0).location, Location::local(m_tmp.path() + QStringLiteral("/desktop/photo.png")));
        QCOMPARE(sources.at(0).size, 3);
        QVERIFY(sources.at(1).isDirectory());
        QCOMPARE(args.at(1).value<Location>(), Location::local(m_tmp.path() + QStringLiteral("/desktop")));
        QCOMPARE(args.at(2).value<Location>(), m_s3->loc(QStringLiteral("b"), QStringLiteral("docs/")));
        QCOMPARE(args.at(3).toBool(), false);

        // Into the folder the files come from: nothing to do.
        PanelWidget desktop(&m_registry);
        desktop.setLocation(Location::local(m_tmp.path() + QStringLiteral("/desktop")));
        QVERIFY(waitIdle(desktop));
        dropOn(desktop, {}, &mime);
        QTest::qWait(50);
        QCOMPARE(requested.count(), 0);
    }

    void mainWindowCopiesAfterDialog()
    {
        MainWindow window(&m_registry);
        PanelWidget* left = window.leftPanel();
        PanelWidget* right = window.rightPanel();
        left->setLocation(Location::local(root()));
        right->setLocation(m_s3->loc(QStringLiteral("b")));
        QVERIFY(waitIdle(*left));
        QVERIFY(waitIdle(*right));
        select(*left, {QStringLiteral("one.txt"), QStringLiteral("dir")});
        std::unique_ptr<QMimeData> mime(left->createDragData(nullptr));

        // The usual Copy dialog opens with the drop target filled in.
        QString shownTarget;
        whenModal([&](QWidget* w) {
            auto* dialog = qobject_cast<TargetDialog*>(w);
            shownTarget = dialog ? dialog->target() : QStringLiteral("<not a TargetDialog>");
            if (dialog)
                dialog->accept();
            else
                w->close();
        });
        QSignalSpy done(&window, &MainWindow::transferFinished);
        QCOMPARE(dropOn(*right, rowOf(*right, QStringLiteral("docs")), mime.get()), Qt::CopyAction);
        QVERIFY(done.wait(10000));
        QCOMPARE(shownTarget, m_s3->loc(QStringLiteral("b"), QStringLiteral("docs/")).displayString());
        QCOMPARE(window.activePanel(), right);
        QCOMPARE(m_s3->get(QStringLiteral("b"), QStringLiteral("docs/one.txt")), QByteArray("1"));
        QCOMPARE(m_s3->get(QStringLiteral("b"), QStringLiteral("docs/dir/inner.txt")), QByteArray("in"));
        QVERIFY(QFile::exists(root() + QStringLiteral("/one.txt"))); // copied, not moved

        // Cancelling the dialog does nothing.
        bool closed = false;
        whenModal([&](QWidget* w) {
            closed = true;
            w->close();
        });
        select(*right, {QStringLiteral("hello.txt")});
        std::unique_ptr<QMimeData> back(right->createDragData(nullptr));
        QCOMPARE(dropOn(*left, rowOf(*left, QStringLiteral("target")), back.get(), Qt::ShiftModifier),
                 Qt::MoveAction);
        QVERIFY(QTest::qWaitFor([&] { return closed; }, 5000));
        QTest::qWait(100);
        QVERIFY(!QFile::exists(root() + QStringLiteral("/target/hello.txt")));
        QVERIFY(m_s3->has(QStringLiteral("b"), QStringLiteral("hello.txt")));
        // A drag between panels never downloads anything for other applications.
        QVERIFY(qobject_cast<EntryMimeData*>(back.get())->exportDir().isEmpty());
    }
};

QTEST_MAIN(TestDragDrop)
#include "tst_dragdrop.moc"
