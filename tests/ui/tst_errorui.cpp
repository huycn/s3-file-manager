// Error messages and the Log dock (task 11.1).

#include "core/LogBuffer.h"
#include "core/Logging.h"
#include "core/ProviderRegistry.h"
#include "models/EntryListModel.h"
#include "providers/local/LocalProvider.h"
#include "ui/ErrorMessage.h"
#include "ui/docks/LogDock.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/panel/PanelWidget.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QItemSelectionModel>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>

#include <algorithm>

using namespace s3fm;
using namespace Qt::StringLiterals;

namespace {

Error s3Error()
{
    Error e = Error::make(ErrorCode::AccessDenied, u"Access denied"_s, u"AccessDenied, HTTP 403"_s);
    e.requestId = u"REQ123"_s;
    e.extendedRequestId = u"HOST456"_s;
    e.hint = u"Ask the bucket owner."_s;
    return e;
}

QPushButton* buttonWithText(QWidget* parent, const QString& text)
{
    const auto buttons = parent->findChildren<QPushButton*>();
    for (QPushButton* b : buttons) {
        if (b->text() == text)
            return b;
    }
    return nullptr;
}

} // namespace

class TestErrorUi : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(u"s3fm-tests"_s);
        m_registry.setLocalProvider(std::make_shared<LocalProvider>());
        m_log.install();
    }

    void cleanupTestCase() { m_log.uninstall(); }

    void init()
    {
        QSettings().clear();
        m_log.clear();
    }

    void cleanup() { setErrorMessageObserver(nullptr); }

    void errorBoxShowsHintAndDetails()
    {
        const auto box = createErrorBox(nullptr, u"Delete"_s, u"Could not delete a.txt"_s, s3Error());
#ifndef Q_OS_MACOS // macOS message boxes have no title: Qt drops it
        QCOMPARE(box->windowTitle(), u"Delete"_s);
#endif
        QCOMPARE(box->text(), u"Could not delete a.txt"_s);
        QVERIFY(box->informativeText().contains(u"Access denied"_s));
        QVERIFY(box->informativeText().contains(u"Ask the bucket owner."_s));
        QVERIFY(box->detailedText().contains(u"Request ID: REQ123"_s));
        QVERIFY(box->detailedText().contains(u"Extended request ID: HOST456"_s));
        QVERIFY(box->detailedText().contains(u"AccessDenied, HTTP 403"_s));

        // Copy Details copies everything and leaves the box open.
        QPushButton* copy = buttonWithText(box.get(), u"&Copy Details"_s);
        QVERIFY(copy);
        box->show();
        QVERIFY(QTest::qWaitForWindowExposed(box.get()));
        copy->click();
        QVERIFY(box->isVisible());
        const QString copied = QApplication::clipboard()->text();
        for (const QString& part : {u"Delete"_s, u"Could not delete a.txt"_s, u"Access denied"_s,
                                    u"Ask the bucket owner."_s, u"REQ123"_s, u"HOST456"_s})
            QVERIFY2(copied.contains(part), qPrintable(part));
        box->close();
    }

    void errorBoxWithoutText()
    {
        // The error's message becomes the main text, not repeated below; general advice as the hint.
        const Error e = Error::make(ErrorCode::NotFound, u"The object does not exist"_s);
        const auto box = createErrorBox(nullptr, u"Open"_s, {}, e);
        QCOMPARE(box->text(), e.message);
        QVERIFY(!box->informativeText().contains(e.message));
        QCOMPARE(box->informativeText(), errorHint(e));
        QCOMPARE(box->detailedText(), u"Error: NotFound"_s);
    }

    void showErrorMessageLogs()
    {
        QString seenTitle;
        Error seen;
        setErrorMessageObserver([&](const QString& title, const QString&, const Error& error) {
            seenTitle = title;
            seen = error;
        });
        showErrorMessage(nullptr, u"New Folder"_s, s3Error());
        QCOMPARE(seenTitle, u"New Folder"_s);
        QCOMPARE(seen.requestId, u"REQ123"_s);
        const QList<LogEntry> entries = m_log.entries();
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries[0].type, QtWarningMsg);
        QCOMPARE(entries[0].category, u"s3fm.ui"_s);
        QVERIFY(entries[0].message.startsWith(u"New Folder: Access denied"_s));
        QVERIFY(entries[0].message.contains(u"REQ123"_s));
        QVERIFY(entries[0].message.contains(u"HOST456"_s));
        QVERIFY(!entries[0].message.contains(u'\n'));

        logError(u"x"_s, Error::cancelled()); // cancellations are not failures
        QCOMPARE(m_log.entries().size(), 1);
    }

    void labelText()
    {
        QCOMPARE(errorLabelText(s3Error()), s3Error().toString() + u"\nAsk the bucket owner."_s);
        const Error plain = Error::make(ErrorCode::Unknown, u"Odd"_s);
        QCOMPARE(errorLabelText(plain), u"Odd"_s);
        QCOMPARE(inlineErrorText(u"Properties"_s, plain), u"Odd"_s);
        QVERIFY(m_log.entries().last().message.startsWith(u"Properties: Odd"_s));
    }

    void panelBannerShowsHintAndDetails()
    {
        QTemporaryDir tmp;
        PanelWidget panel(&m_registry);
        panel.resize(600, 400);
        panel.show();
        panel.setLocation(Location::local(tmp.path()));
        QVERIFY(QTest::qWaitFor([&] { return panel.location().isValid() && !panel.model()->isLoading(); }));
        panel.setLocation(Location::local(tmp.filePath(u"missing"_s)));
        QPushButton* details = buttonWithText(&panel, u"Details…"_s);
        QVERIFY(details);
        QVERIFY(QTest::qWaitFor([&] { return details->isVisible(); }));
        QLabel* label = nullptr;
        const auto labels = panel.findChildren<QLabel*>();
        for (QLabel* l : labels) {
            if (l->text().startsWith(u"Cannot open"_s))
                label = l;
        }
        QVERIFY(label);
        const QStringList lines = label->text().split(u'\n');
        QCOMPARE(lines.size(), 2);
        QCOMPARE(lines[1], errorHint(Error::make(ErrorCode::NotFound, {})));
        const QList<LogEntry> entries = m_log.entries();
        const auto logged = std::find_if(entries.begin(), entries.end(), [](const LogEntry& e) {
            return e.message.startsWith(u"Cannot open"_s);
        });
        QVERIFY(logged != entries.end());
        QCOMPARE(logged->message.count(u"No such file"_s), 1); // the message once, not repeated
        QVERIFY(logged->message.endsWith(u" | Error: NotFound"_s));
    }

    void logDockFiltersAndCopies()
    {
        LogBuffer buffer;
        LogDock dock(&buffer);
        buffer.append(QtDebugMsg, u"s3fm.s3"_s, u"debug line"_s);
        buffer.append(QtInfoMsg, u"s3fm.transfer"_s, u"job started"_s);
        buffer.append(QtWarningMsg, u"s3fm.s3"_s, u"listing failed REQ9"_s);
        buffer.append(QtCriticalMsg, u"s3fm.ui"_s, u"broken"_s);
        QVERIFY(QTest::qWaitFor([&] { return dock.model()->rowCount() == 4; }));

        QCOMPARE(dock.visibleEntries().size(), 3); // info and above by default
        dock.setMinimumSeverity(logSeverity(QtDebugMsg));
        QCOMPARE(dock.visibleEntries().size(), 4);
        dock.setMinimumSeverity(logSeverity(QtWarningMsg));
        QCOMPARE(dock.visibleEntries().size(), 2);
        dock.setCategory(u"s3fm.s3"_s);
        QCOMPARE(dock.visibleEntries().size(), 1);
        dock.setCategory({});
        dock.setFilterText(u"req9"_s); // case-insensitive
        QCOMPARE(dock.visibleEntries().size(), 1);
        QCOMPARE(dock.visibleEntries().first().message, u"listing failed REQ9"_s);
        dock.setFilterText({});

        // Categories seen so far are offered.
        auto* category = dock.findChild<QComboBox*>();
        QVERIFY(category);
        QStringList offered;
        const auto combos = dock.findChildren<QComboBox*>();
        for (QComboBox* c : combos) {
            for (int i = 0; i < c->count(); ++i)
                offered.push_back(c->itemData(i).toString());
        }
        for (const QString& c : {u"s3fm.s3"_s, u"s3fm.transfer"_s, u"s3fm.ui"_s})
            QVERIFY2(offered.contains(c), qPrintable(c));

        // Copy: the selected rows, else everything shown.
        QCOMPARE(dock.selectedText().count(u'\n'), 1); // two rows (warnings and errors)
        dock.view()->selectionModel()->select(dock.view()->model()->index(1, 0),
                                              QItemSelectionModel::Select | QItemSelectionModel::Rows);
        dock.copySelection();
        QVERIFY(QApplication::clipboard()->text().endsWith(u"Error  s3fm.ui  broken"_s));
        QVERIFY(!QApplication::clipboard()->text().contains(u'\n'));

        QTemporaryDir tmp;
        const QString path = tmp.filePath(u"out.log"_s);
        QVERIFY(dock.save(path));
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QString saved = QString::fromUtf8(f.readAll());
        QVERIFY(saved.contains(u"listing failed REQ9"_s));
        QVERIFY(!saved.contains(u"job started"_s)); // filtered out
        QVERIFY(saved.endsWith(u'\n'));

        dock.clear();
        QCOMPARE(dock.model()->rowCount(), 0);
        buffer.append(QtWarningMsg, u"s3fm.s3"_s, u"new"_s);
        QVERIFY(QTest::qWaitFor([&] { return dock.model()->rowCount() == 1; }));
    }

    void logDockDropsWhatTheBufferDropped()
    {
        LogBuffer buffer(5);
        LogDock dock(&buffer);
        for (int i = 0; i < 12; ++i)
            buffer.append(QtWarningMsg, u"c"_s, QString::number(i));
        QVERIFY(QTest::qWaitFor([&] { return dock.model()->rowCount() > 0; }));
        QCOMPARE(dock.model()->rowCount(), 5);
        QCOMPARE(dock.model()->entry(0).message, u"7"_s);
        for (int i = 12; i < 15; ++i)
            buffer.append(QtWarningMsg, u"c"_s, QString::number(i));
        QVERIFY(QTest::qWaitFor([&] { return dock.model()->entry(4).message == u"14"_s; }));
        QCOMPARE(dock.model()->rowCount(), 5);
        QCOMPARE(dock.model()->entry(0).message, u"10"_s);
    }

    void mainWindowLogDock()
    {
        MainWindow window(&m_registry);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* dock = window.findChild<LogDock*>();
        QVERIFY(dock);
        QCOMPARE(dock->model()->rowCount(), m_log.entries().size()); // the installed buffer
        QVERIFY(!dock->isVisible());
        QAction* toggle = nullptr;
        const auto actions = window.actions();
        for (QAction* a : actions) {
            if (a->objectName() == u"showLog"_s)
                toggle = a;
        }
        QVERIFY(toggle);
        QCOMPARE(toggle->shortcut(), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_L));
        toggle->trigger();
        QVERIFY(dock->isVisible());
        qCWarning(lcS3) << "seen in the dock";
        QVERIFY(QTest::qWaitFor([&] {
            return dock->model()->rowCount() > 0 &&
                   dock->model()->entry(dock->model()->rowCount() - 1).message == u"seen in the dock"_s;
        }));
    }

private:
    ProviderRegistry m_registry;
    LogBuffer m_log;
};

QTEST_MAIN(TestErrorUi)
#include "tst_errorui.moc"
