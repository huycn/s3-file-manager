// Application log buffer and error details (task 11.1).

#include "core/Error.h"
#include "core/LogBuffer.h"
#include "core/Logging.h"
#include "transfer/TransferTypes.h"

#include <QLoggingCategory>
#include <QMutex>
#include <QSignalSpy>
#include <QTest>
#include <QThreadPool>

#include <atomic>

using namespace s3fm;
using namespace Qt::StringLiterals;

namespace {

QStringList g_forwarded; // messages the previous handler received (from any thread)
QMutex g_forwardedMutex;
QtMessageHandler g_original = nullptr;

void recordingHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    Q_UNUSED(type)
    Q_UNUSED(context)
    QMutexLocker lock(&g_forwardedMutex);
    g_forwarded.push_back(message);
}

} // namespace

class TestLogBuffer : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        g_forwarded.clear();
        g_original = qInstallMessageHandler(recordingHandler);
    }

    void cleanup() { qInstallMessageHandler(g_original); }

    void keepsTheLastEntries()
    {
        LogBuffer buffer(3);
        for (int i = 1; i <= 5; ++i)
            buffer.append(QtInfoMsg, u"s3fm.test"_s, QString::number(i));
        const QList<LogEntry> all = buffer.entries();
        QCOMPARE(all.size(), 3);
        QCOMPARE(all.first().message, u"3"_s);
        QCOMPARE(all.first().serial, 3);
        QCOMPARE(all.last().serial, 5);
        QCOMPARE(buffer.lastSerial(), 5);
        QCOMPARE(buffer.entriesAfter(4).size(), 1);
        QCOMPARE(buffer.entriesAfter(1).size(), 3); // older ones are gone
        QCOMPARE(buffer.entriesAfter(5).size(), 0);
        buffer.clear();
        QVERIFY(buffer.entries().isEmpty());
        buffer.append(QtWarningMsg, u"s3fm.test"_s, u"after"_s);
        QCOMPARE(buffer.entries().first().serial, 6); // serials are never reused
        QCOMPARE(buffer.entriesAfter(5).size(), 1);
    }

    void notifiesOncePerEventLoopPass()
    {
        LogBuffer buffer;
        QSignalSpy added(&buffer, &LogBuffer::entriesAdded);
        for (int i = 0; i < 100; ++i)
            buffer.append(QtInfoMsg, u"c"_s, u"m"_s);
        QCOMPARE(added.size(), 0); // queued
        QVERIFY(added.wait(1000));
        QCOMPARE(added.size(), 1);
        buffer.append(QtInfoMsg, u"c"_s, u"m"_s);
        QVERIFY(added.wait(1000));
        QCOMPARE(added.size(), 2);
    }

    void receivesQtMessagesAndForwardsThem()
    {
        LogBuffer buffer;
        buffer.install();
        QCOMPARE(LogBuffer::installed(), &buffer);
        qCWarning(lcS3) << "listing failed";
        qCInfo(lcTransfer) << "job started";
        qCDebug(lcS3) << "not enabled"; // debug is off by default: never reaches a handler
        const QList<LogEntry> entries = buffer.entries();
        QCOMPARE(entries.size(), 2);
        QCOMPARE(entries[0].type, QtWarningMsg);
        QCOMPARE(entries[0].category, u"s3fm.s3"_s);
        QCOMPARE(entries[0].message, u"listing failed"_s);
        QCOMPARE(entries[1].category, u"s3fm.transfer"_s);
        QCOMPARE(g_forwarded, (QStringList{u"listing failed"_s, u"job started"_s})); // stderr still gets them
        buffer.uninstall();
        QCOMPARE(LogBuffer::installed(), nullptr);
        qCWarning(lcS3) << "after";
        QCOMPARE(buffer.entries().size(), 2);
        QCOMPARE(g_forwarded.last(), u"after"_s); // the previous handler is back
    }

    void destructionUninstalls()
    {
        {
            LogBuffer buffer;
            buffer.install();
        }
        QCOMPARE(LogBuffer::installed(), nullptr);
        qCWarning(lcS3) << "still logged";
        QCOMPARE(g_forwarded.last(), u"still logged"_s);
    }

    void appendsFromManyThreads()
    {
        LogBuffer buffer(100000);
        buffer.install();
        QThreadPool pool;
        pool.setMaxThreadCount(8);
        for (int t = 0; t < 8; ++t) {
            pool.start([t] {
                for (int i = 0; i < 500; ++i)
                    qCInfo(lcTransfer) << t << i;
            });
        }
        pool.waitForDone();
        buffer.uninstall();
        const QList<LogEntry> entries = buffer.entries();
        QCOMPARE(entries.size(), 8 * 500);
        for (qsizetype i = 1; i < entries.size(); ++i)
            QCOMPARE(entries[i].serial, entries[i - 1].serial + 1);
    }

    void severityAndFormat()
    {
        QVERIFY(logSeverity(QtDebugMsg) < logSeverity(QtInfoMsg));
        QVERIFY(logSeverity(QtInfoMsg) < logSeverity(QtWarningMsg)); // QtInfoMsg's value is the largest
        QVERIFY(logSeverity(QtWarningMsg) < logSeverity(QtCriticalMsg));
        LogEntry e;
        e.time = QDateTime(QDate(2026, 12, 1), QTime(10, 15, 2, 123));
        e.type = QtWarningMsg;
        e.category = u"s3fm.s3"_s;
        e.message = u"text"_s;
        QCOMPARE(formatLogEntries({e, e}), u"2026-12-01 10:15:02.123  Warning  s3fm.s3  text\n"
                                           "2026-12-01 10:15:02.123  Warning  s3fm.s3  text"_s);
    }

    void errorDetailsAndHints()
    {
        Error e = Error::make(ErrorCode::AccessDenied, u"Access denied"_s, u"AccessDenied, HTTP 403"_s);
        e.requestId = u"REQ1"_s;
        e.extendedRequestId = u"HOST2"_s;
        QCOMPARE(e.technicalDetails(),
                 u"Error: AccessDenied\nDetails: AccessDenied, HTTP 403\nRequest ID: REQ1\n"
                 "Extended request ID: HOST2"_s);
        QVERIFY(!errorHint(e).isEmpty()); // general advice for the code
        e.hint = u"Ask the owner."_s;
        QCOMPARE(errorHint(e), u"Ask the owner."_s); // the error's own hint wins
        QVERIFY(errorHint(Error::cancelled()).isEmpty());
        QVERIFY(errorHint(Error::make(ErrorCode::Unknown, u"x"_s)).isEmpty());
        for (ErrorCode code :
             {ErrorCode::NotFound, ErrorCode::Network, ErrorCode::Timeout, ErrorCode::Io,
              ErrorCode::Authentication, ErrorCode::Throttled, ErrorCode::AlreadyExists, ErrorCode::NotEmpty})
            QVERIFY2(!errorHint(Error::make(code, u"x"_s)).isEmpty(), qPrintable(errorCodeName(code)));
        QCOMPARE(Error::make(ErrorCode::Io, u"m"_s).technicalDetails(), u"Error: Io"_s);
    }

    void errorJsonKeepsRequestIdsAndHint()
    {
        Error e = Error::make(ErrorCode::Throttled, u"slow"_s, u"SlowDown, HTTP 503"_s);
        e.requestId = u"R"_s;
        e.extendedRequestId = u"X"_s;
        e.hint = u"wait"_s;
        const Error back = errorFromJson(errorToJson(e));
        QCOMPARE(back.code, ErrorCode::Throttled);
        QCOMPARE(back.detail, e.detail);
        QCOMPARE(back.requestId, u"R"_s);
        QCOMPARE(back.extendedRequestId, u"X"_s);
        QCOMPARE(back.hint, u"wait"_s);
        QVERIFY(!errorToJson(Error::make(ErrorCode::Io, u"m"_s)).contains(u"hint"_s)); // only when set
    }
};

QTEST_GUILESS_MAIN(TestLogBuffer)
#include "tst_logbuffer.moc"
