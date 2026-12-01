// Quick View dock (task 10.4): text, pretty JSON, CSV tables, images and hex; partial reads
// with Load More; image size limit; cache; debounce; nothing read while hidden; the main
// window action that follows the active panel.

#include "common/MemoryProvider.h"
#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "models/EntrySortProxy.h"
#include "providers/local/LocalProvider.h"
#include "ui/docks/QuickViewDock.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/panel/PanelView.h"
#include "ui/panel/PanelWidget.h"

#include <QAction>
#include <QBuffer>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QLabel>
#include <QMenuBar>
#include <QPainter>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace s3fm;
using test::MemoryProvider;
using Shown = QuickViewDock::Shown;
using Mode = QuickViewDock::Mode;

namespace {

void write(const QString& path, const QByteArray& data)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

QByteArray png(int w, int h, bool noise = false)
{
    QImage image(w, h, QImage::Format_ARGB32);
    image.fill(Qt::darkCyan);
    if (noise) {
        for (int y = 0; y < h; ++y) {
            auto* line = reinterpret_cast<quint32*>(image.scanLine(y));
            for (int x = 0; x < w; ++x)
                line[x] = QRandomGenerator::global()->generate();
        }
    }
    QByteArray out;
    QBuffer buffer(&out);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return out;
}

QString status(const QuickViewDock& dock)
{
    return dock.findChild<QLabel*>(QStringLiteral("status"))->text();
}

} // namespace

class TestQuickView : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    ProviderRegistry m_registry;
    std::shared_ptr<MemoryProvider> m_mem;

    Entry local(const QString& rel) const
    {
        return LocalProvider::entryFromFileInfo(QFileInfo(m_tmp.filePath(rel)));
    }
    Entry remote(const QString& key)
    {
        OperationContext ctx;
        auto e = m_mem->stat(m_mem->loc(QStringLiteral("b"), key), ctx);
        return e ? e.value() : Entry{};
    }

    // Shows `entry` and waits until it is on screen.
    static bool show(QuickViewDock& dock, const std::optional<Entry>& entry)
    {
        QSignalSpy spy(&dock, &QuickViewDock::shownChanged);
        dock.setEntry(entry);
        return spy.wait(5000) || !spy.isEmpty();
    }
    static bool waitShown(QuickViewDock& dock, const std::function<void()>& action)
    {
        QSignalSpy spy(&dock, &QuickViewDock::shownChanged);
        action();
        return spy.wait(5000) || !spy.isEmpty();
    }

    std::unique_ptr<QuickViewDock> makeDock()
    {
        auto dock = std::make_unique<QuickViewDock>(&m_registry);
        dock->setDelay(0);
        dock->resize(500, 400);
        dock->show();
        return dock;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("s3fm-tests"));
        QCoreApplication::setApplicationName(QStringLiteral("tst_quickview"));
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        m_registry.setS3Factory([this](const QString&) -> std::shared_ptr<Provider> { return m_mem; });
        write(m_tmp.filePath(QStringLiteral("notes.txt")), "hello\nworld\n");
        write(m_tmp.filePath(QStringLiteral("data.json")), "{\"name\":\"x\",\"list\":[1,2]}");
        write(m_tmp.filePath(QStringLiteral("broken.json")), "{\"name\": }");
        write(m_tmp.filePath(QStringLiteral("table.csv")), "id;name\n1;alpha\n2;\"be;ta\"\n");
        write(m_tmp.filePath(QStringLiteral("pic.png")), png(40, 30));
        write(m_tmp.filePath(QStringLiteral("blob.bin")), QByteArray("\x00\x01\x02\x03\xff", 5));
        write(m_tmp.filePath(QStringLiteral("empty.txt")), {});
        QDir().mkpath(m_tmp.filePath(QStringLiteral("folder")));
    }

    void init()
    {
        QSettings().clear();
        m_mem = std::make_shared<MemoryProvider>(QStringLiteral("m"));
        m_mem->addBucket(QStringLiteral("b"));
        m_registry.invalidateConnection(QStringLiteral("m"));
    }

    void kinds()
    {
        auto dock = makeDock();
        QVERIFY(show(*dock, local(QStringLiteral("notes.txt"))));
        QCOMPARE(dock->shown(), Shown::Text);
        QCOMPARE(dock->shownText(), QStringLiteral("hello\nworld\n"));
        QCOMPARE(dock->findChild<QLabel*>(QStringLiteral("title"))->text(), QStringLiteral("notes.txt"));

        QVERIFY(show(*dock, local(QStringLiteral("data.json"))));
        QCOMPARE(dock->shown(), Shown::Json);
        QVERIFY(dock->shownText().contains(QStringLiteral("\n    \"list\": [\n")));

        QVERIFY(show(*dock, local(QStringLiteral("broken.json"))));
        QCOMPARE(dock->shown(), Shown::Text);
        QVERIFY2(status(*dock).contains(QStringLiteral("Not valid JSON")), qPrintable(status(*dock)));

        QVERIFY(show(*dock, local(QStringLiteral("table.csv"))));
        QCOMPARE(dock->shown(), Shown::Table);
        QCOMPARE(dock->table()->rowCount(), 2);
        QCOMPARE(dock->table()->columnCount(), 2);
        QCOMPARE(dock->table()->horizontalHeaderItem(1)->text(), QStringLiteral("name"));
        QCOMPARE(dock->table()->item(1, 1)->text(), QStringLiteral("be;ta"));

        QVERIFY(show(*dock, local(QStringLiteral("pic.png"))));
        QCOMPARE(dock->shown(), Shown::Image);
        QCOMPARE(dock->image().size(), QSize(40, 30));
        QVERIFY(
            dock->findChild<QLabel*>(QStringLiteral("details"))->text().contains(QStringLiteral("40 × 30")));

        QVERIFY(show(*dock, local(QStringLiteral("blob.bin"))));
        QCOMPARE(dock->shown(), Shown::Hex);
        QVERIFY(dock->shownText().startsWith(QStringLiteral("00000000  00 01 02 03 ff")));

        QVERIFY(show(*dock, local(QStringLiteral("empty.txt"))));
        QCOMPARE(dock->shown(), Shown::Text);
        QVERIFY(status(*dock).contains(QStringLiteral("Empty file")));

        QVERIFY(show(*dock, local(QStringLiteral("folder"))));
        QCOMPARE(dock->shown(), Shown::Message);
        QVERIFY(dock->shownText().contains(QStringLiteral("folder")));

        QVERIFY(show(*dock, std::nullopt));
        QCOMPARE(dock->shown(), Shown::Nothing);

        // A missing file says why.
        Entry gone = local(QStringLiteral("notes.txt"));
        gone.location = Location::local(m_tmp.filePath(QStringLiteral("gone.txt")));
        gone.name = QStringLiteral("gone.txt");
        QVERIFY(show(*dock, gone));
        QCOMPARE(dock->shown(), Shown::Message);
        QVERIFY(dock->shownText().startsWith(QStringLiteral("Cannot show the file")));
    }

    void modes()
    {
        auto dock = makeDock();
        QVERIFY(show(*dock, local(QStringLiteral("data.json"))));
        dock->setMode(Mode::Text);
        QCOMPARE(dock->shown(), Shown::Text);
        QCOMPARE(dock->shownText(), QStringLiteral("{\"name\":\"x\",\"list\":[1,2]}"));
        dock->setMode(Mode::Hex);
        QCOMPARE(dock->shown(), Shown::Hex);
        // Image view of something that is no image falls back to hex.
        dock->setMode(Mode::Image);
        QCOMPARE(dock->shown(), Shown::Hex);
        QVERIFY(status(*dock).contains(QStringLiteral("Not an image")));
        // Formatted: CSV as a table even under another name.
        dock->setMode(Mode::Formatted);
        QVERIFY(show(*dock, local(QStringLiteral("table.csv"))));
        QCOMPARE(dock->shown(), Shown::Table);
        // The mode is remembered, and the combo box follows.
        QCOMPARE(QSettings().value(QStringLiteral("quickView/mode")).toInt(), int(Mode::Formatted));
        auto* box = dock->findChild<QComboBox*>(QStringLiteral("mode"));
        QCOMPARE(box->currentData().toInt(), int(Mode::Formatted));
        box->setCurrentIndex(box->findData(int(Mode::Auto)));
        QCOMPARE(dock->mode(), Mode::Auto);
        QuickViewDock again(&m_registry);
        QCOMPARE(again.mode(), Mode::Auto);
    }

    void partialReadsAndLoadMore()
    {
        const qint64 chunk = QuickViewDock::kChunk;
        QByteArray big;
        for (int i = 0; big.size() < 2 * chunk + 1000; ++i)
            big += "line " + QByteArray::number(i) + '\n';
        m_mem->put(QStringLiteral("b"), QStringLiteral("big.log"), big);
        auto dock = makeDock();
        QVERIFY(show(*dock, remote(QStringLiteral("big.log"))));
        QCOMPARE(dock->shown(), Shown::Text);
        QCOMPARE(m_mem->readCount.load(), 1);
        QCOMPARE(m_mem->bytesRead.load(), chunk);
        QCOMPARE(dock->loadedBytes(), chunk);
        QVERIFY(dock->canLoadMore());
        QVERIFY2(status(*dock).startsWith(QStringLiteral("First 256")), qPrintable(status(*dock)));
        QVERIFY(dock->findChild<QPushButton*>(QStringLiteral("loadMore"))->isVisible());

        QVERIFY(waitShown(*dock, [&] { dock->loadMore(); }));
        QCOMPARE(dock->loadedBytes(), 2 * chunk);
        QVERIFY(waitShown(*dock, [&] { dock->loadMore(); }));
        QCOMPARE(dock->loadedBytes(), big.size());
        QVERIFY(!dock->canLoadMore());
        QCOMPARE(dock->shownText().toUtf8(), big);
        QCOMPARE(m_mem->readCount.load(), 3);

        // Cut JSON is shown raw, with a hint.
        QByteArray json = "[";
        while (json.size() < chunk + 10)
            json += "{\"k\": \"vvvvvvvvvvvvvvvvvvvv\"},";
        json += "{}]";
        m_mem->put(QStringLiteral("b"), QStringLiteral("big.json"), json);
        QVERIFY(show(*dock, remote(QStringLiteral("big.json"))));
        QCOMPARE(dock->shown(), Shown::Text);
        QVERIFY(status(*dock).contains(QStringLiteral("whole file")));
        QVERIFY(waitShown(*dock, [&] { dock->loadMore(); }));
        QCOMPARE(dock->shown(), Shown::Json);
    }

    void images()
    {
        auto dock = makeDock();
        // Bigger than one chunk, below the limit: read whole at once.
        const QByteArray noisy = png(400, 300, true);
        QVERIFY(noisy.size() > QuickViewDock::kChunk);
        m_mem->put(QStringLiteral("b"), QStringLiteral("noise.png"), noisy);
        QVERIFY(show(*dock, remote(QStringLiteral("noise.png"))));
        QCOMPARE(dock->shown(), Shown::Image);
        QCOMPARE(dock->image().size(), QSize(400, 300));
        QCOMPARE(m_mem->readCount.load(), 1);
        // Another view of the same data needs no new read.
        dock->setMode(Mode::Hex);
        QCOMPARE(dock->shown(), Shown::Hex);
        QCOMPARE(m_mem->readCount.load(), 1);
        dock->setMode(Mode::Auto);

        // Above the limit: not read; another view reads the first chunk.
        m_mem->put(QStringLiteral("b"), QStringLiteral("huge.png"),
                   QByteArray(QuickViewDock::kImageLimit + 1, 'x'));
        QVERIFY(show(*dock, remote(QStringLiteral("huge.png"))));
        QCOMPARE(dock->shown(), Shown::Message);
        QVERIFY(dock->shownText().contains(QStringLiteral("too large")));
        QCOMPARE(m_mem->readCount.load(), 1);
        QVERIFY(waitShown(*dock, [&] { dock->setMode(Mode::Hex); }));
        QCOMPARE(dock->shown(), Shown::Hex);
        QCOMPARE(dock->loadedBytes(), QuickViewDock::kChunk);

        // A text file looked at as an image whose rest is still unread: read the rest first.
        dock->setMode(Mode::Auto);
        QByteArray text(QuickViewDock::kChunk + 50, 'a');
        m_mem->put(QStringLiteral("b"), QStringLiteral("long.txt"), text);
        QVERIFY(show(*dock, remote(QStringLiteral("long.txt"))));
        QCOMPARE(dock->loadedBytes(), QuickViewDock::kChunk);
        QVERIFY(waitShown(*dock, [&] { dock->setMode(Mode::Image); }));
        QCOMPARE(dock->loadedBytes(), text.size());
        QCOMPARE(dock->shown(), Shown::Hex); // not an image
    }

    void cacheDebounceAndHidden()
    {
        for (int i = 0; i < 5; ++i)
            m_mem->put(QStringLiteral("b"), QStringLiteral("f%1.txt").arg(i),
                       "content " + QByteArray::number(i));
        auto dock = makeDock();
        QVERIFY(show(*dock, remote(QStringLiteral("f0.txt"))));
        QVERIFY(show(*dock, remote(QStringLiteral("f1.txt"))));
        QVERIFY(show(*dock, remote(QStringLiteral("f0.txt"))));
        QCOMPARE(dock->shownText(), QStringLiteral("content 0"));
        QCOMPARE(m_mem->readCount.load(), 2); // the second f0 came from the cache

        // The same entry again (a refreshed listing) does nothing.
        QSignalSpy spy(dock.get(), &QuickViewDock::shownChanged);
        dock->setEntry(remote(QStringLiteral("f0.txt")));
        QTest::qWait(50);
        QCOMPARE(spy.count(), 0);

        // Moving quickly over several files reads only where the cursor stops.
        dock->setDelay(100);
        for (int i = 2; i < 5; ++i)
            dock->setEntry(remote(QStringLiteral("f%1.txt").arg(i)));
        QVERIFY(spy.wait(5000));
        QCOMPARE(dock->shownText(), QStringLiteral("content 4"));
        QCOMPARE(m_mem->readCount.load(), 3);

        // Hidden: nothing is read until the dock shows again.
        dock->setDelay(0);
        dock->hide();
        dock->setEntry(remote(QStringLiteral("f2.txt")));
        QTest::qWait(50);
        QCOMPARE(m_mem->readCount.load(), 3);
        QVERIFY(waitShown(*dock, [&] { dock->show(); }));
        QCOMPARE(dock->shownText(), QStringLiteral("content 2"));
        QCOMPARE(m_mem->readCount.load(), 4);
    }

    void mainWindowFollowsActivePanel()
    {
        MainWindow window(&m_registry);
        QAction* a = window.action(QStringLiteral("quickView"));
        QVERIFY(a);
        QCOMPARE(a->shortcut(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Q));
        bool inViewMenu = false;
        for (QAction* m : window.menuBar()->actions()) {
            if (m->menu() && m->menu()->actions().contains(a))
                inViewMenu = m->text() == QStringLiteral("&View");
        }
        QVERIFY(inViewMenu);

        PanelWidget& l = *window.leftPanel();
        PanelWidget& r = *window.rightPanel();
        l.setLocation(Location::local(m_tmp.path()));
        r.setLocation(Location::local(m_tmp.filePath(QStringLiteral("folder"))));
        QVERIFY(QTest::qWaitFor([&] { return !l.model()->isLoading() && !r.model()->isLoading(); }, 5000));
        window.setActivePanel(&l);
        window.show();
        QuickViewDock* dock = window.quickViewDock();
        dock->setDelay(0);
        QVERIFY(!dock->isVisible());
        a->trigger();
        QVERIFY(dock->isVisible());

        auto select = [&](PanelWidget& panel, const QString& name) {
            for (int row = 0; row < panel.proxy()->rowCount(); ++row) {
                const QModelIndex idx = panel.proxy()->index(row, 0);
                if (idx.data().toString() == name) {
                    panel.view()->setCurrentIndex(idx);
                    return true;
                }
            }
            return false;
        };
        QVERIFY(waitShown(*dock, [&] { QVERIFY(select(l, QStringLiteral("notes.txt"))); }));
        QCOMPARE(dock->entry()->name, QStringLiteral("notes.txt"));
        QVERIFY(waitShown(*dock, [&] { QVERIFY(select(l, QStringLiteral("data.json"))); }));
        QCOMPARE(dock->shown(), Shown::Json);
        // The other panel takes over when it becomes active (the empty folder: "..").
        QVERIFY(waitShown(*dock, [&] { window.setActivePanel(&r); }));
        QCOMPARE(dock->shown(), Shown::Nothing);
        // Changes in the inactive panel are ignored.
        select(l, QStringLiteral("notes.txt"));
        QTest::qWait(50);
        QCOMPARE(dock->shown(), Shown::Nothing);
    }
};

QTEST_MAIN(TestQuickView)
#include "tst_quickview.moc"
