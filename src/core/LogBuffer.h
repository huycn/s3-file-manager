#pragma once

#include <QDateTime>
#include <QList>
#include <QMutex>
#include <QObject>
#include <QString>

#include <atomic>
#include <deque>

namespace s3fm {

// One message of the application log (task 11.1).
struct LogEntry
{
    qint64 serial = 0; // increases by one per message, never reused
    QDateTime time;
    QtMsgType type = QtDebugMsg;
    QString category;
    QString message;
};

// Severity order of QtMsgType (debug < info < warning < critical < fatal); QtMsgType's own
// values put info after fatal.
int logSeverity(QtMsgType type);
// "Debug", "Info", "Warning", "Error", "Fatal" (translated).
QString logLevelName(QtMsgType type);
// One line per entry: "2026-12-01 10:15:02.123  Warning  s3fm.s3  text".
QString formatLogEntries(const QList<LogEntry>& entries);

// Keeps the last `capacity` messages that pass the logging rules (QT_LOGGING_RULES,
// category defaults), from any thread. install() routes Qt's message handler here; the
// previous handler still gets every message (stderr, journald). `entriesAdded` is
// emitted in the buffer's thread, at most once per event loop pass.
class LogBuffer : public QObject
{
    Q_OBJECT

public:
    static constexpr int DefaultCapacity = 10000;

    explicit LogBuffer(int capacity = DefaultCapacity, QObject* parent = nullptr);
    ~LogBuffer() override;

    // Makes this buffer receive Qt's messages until it is destroyed or uninstall() is called.
    void install();
    void uninstall();
    // The buffer install() was last called on (nullptr when none).
    static LogBuffer* installed();

    void append(QtMsgType type, const QString& category, const QString& message);
    // Entries with serial > `after`, oldest first.
    QList<LogEntry> entriesAfter(qint64 after) const;
    QList<LogEntry> entries() const { return entriesAfter(0); }
    qint64 lastSerial() const;
    int capacity() const { return m_capacity; }
    void clear();

Q_SIGNALS:
    void entriesAdded();
    void cleared();

private:
    void notify();

    const int m_capacity;
    mutable QMutex m_mutex;
    std::deque<LogEntry> m_entries;
    qint64 m_serial = 0;
    std::atomic_bool m_notifyPending{false};
};

} // namespace s3fm
