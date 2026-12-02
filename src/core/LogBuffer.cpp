#include "core/LogBuffer.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QMutexLocker>
#include <QStringList>

namespace s3fm {

namespace {

struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::LogBuffer)
};

std::atomic<LogBuffer*> g_installed{nullptr};
QtMessageHandler g_previous = nullptr;
thread_local bool t_inHandler = false; // a message logged while handling one is not recorded

void messageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    if (!t_inHandler) {
        t_inHandler = true;
        if (LogBuffer* buffer = g_installed.load())
            buffer->append(type, QString::fromUtf8(context.category ? context.category : "default"), message);
        t_inHandler = false;
    }
    if (g_previous)
        g_previous(type, context, message);
}

} // namespace

int logSeverity(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:
        return 0;
    case QtInfoMsg:
        return 1;
    case QtWarningMsg:
        return 2;
    case QtCriticalMsg:
        return 3;
    case QtFatalMsg:
        return 4;
    }
    return 0;
}

QString logLevelName(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:
        return Tr::tr("Debug");
    case QtInfoMsg:
        return Tr::tr("Info");
    case QtWarningMsg:
        return Tr::tr("Warning");
    case QtCriticalMsg:
        return Tr::tr("Error");
    case QtFatalMsg:
        return Tr::tr("Fatal");
    }
    return {};
}

QString formatLogEntries(const QList<LogEntry>& entries)
{
    QStringList lines;
    lines.reserve(entries.size());
    for (const LogEntry& e : entries) {
        lines.push_back(QStringLiteral("%1  %2  %3  %4")
                            .arg(e.time.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")),
                                 logLevelName(e.type), e.category, e.message));
    }
    return lines.join(u'\n');
}

LogBuffer::LogBuffer(int capacity, QObject* parent) : QObject(parent), m_capacity(qMax(1, capacity)) {}

LogBuffer::~LogBuffer()
{
    uninstall();
}

void LogBuffer::install()
{
    LogBuffer* expected = nullptr;
    if (g_installed.load() == this)
        return;
    if (g_installed.compare_exchange_strong(expected, this)) {
        g_previous = qInstallMessageHandler(messageHandler);
        return;
    }
    g_installed.store(this); // replaces another buffer; the handler is already ours
}

void LogBuffer::uninstall()
{
    LogBuffer* self = this;
    if (g_installed.compare_exchange_strong(self, nullptr)) {
        qInstallMessageHandler(g_previous);
        g_previous = nullptr;
    }
}

LogBuffer* LogBuffer::installed()
{
    return g_installed.load();
}

void LogBuffer::append(QtMsgType type, const QString& category, const QString& message)
{
    {
        QMutexLocker lock(&m_mutex);
        LogEntry e;
        e.serial = ++m_serial;
        e.time = QDateTime::currentDateTime();
        e.type = type;
        e.category = category;
        e.message = message;
        m_entries.push_back(std::move(e));
        while (m_entries.size() > size_t(m_capacity))
            m_entries.pop_front();
    }
    notify();
}

void LogBuffer::notify()
{
    if (m_notifyPending.exchange(true))
        return;
    QMetaObject::invokeMethod(
        this,
        [this] {
            m_notifyPending = false;
            Q_EMIT entriesAdded();
        },
        Qt::QueuedConnection);
}

QList<LogEntry> LogBuffer::entriesAfter(qint64 after) const
{
    QMutexLocker lock(&m_mutex);
    QList<LogEntry> out;
    if (m_entries.empty())
        return out;
    const qint64 first = m_entries.front().serial; // serials are contiguous
    const size_t start = after < first ? 0 : size_t(after - first + 1);
    for (size_t i = start; i < m_entries.size(); ++i)
        out.push_back(m_entries[i]);
    return out;
}

qint64 LogBuffer::lastSerial() const
{
    QMutexLocker lock(&m_mutex);
    return m_serial;
}

void LogBuffer::clear()
{
    {
        QMutexLocker lock(&m_mutex);
        m_entries.clear();
    }
    Q_EMIT cleared();
}

} // namespace s3fm
