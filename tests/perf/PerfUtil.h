#pragma once

// Helpers for the performance checks (tests/perf): heap measurement and a timing report.

#include <QList>
#include <QString>
#include <QtGlobal>

#include <cmath>
#include <cstdio>
#include <limits>

#if defined(__GLIBC__)
#include <malloc.h>
#endif

namespace s3fm::perf {

// Heap statistics are only available with glibc; memory rows are skipped elsewhere.
inline bool heapStatsAvailable()
{
#if defined(__GLIBC__)
    return true;
#else
    return false;
#endif
}

// Bytes currently allocated on the heap (0 without heapStatsAvailable()).
inline qint64 heapInUse()
{
#if defined(__GLIBC__)
    malloc_trim(0);
    const struct mallinfo2 info = mallinfo2();
    return qint64(info.uordblks + info.hblkhd);
#else
    return 0;
#endif
}

inline bool strict()
{
    return qEnvironmentVariableIntValue("S3FM_PERF_STRICT") != 0;
}

// Steps with a value, a unit and an upper budget; printed at the end of a test.
class Report
{
public:
    explicit Report(QString title) : m_title(std::move(title)) {}

    void add(const QString& step, double ms, double budgetMs) { addValue(step, ms, budgetMs, "ms"); }
    // Bytes (may be negative: memory freed); ignored without heap statistics.
    void addMemory(const QString& what, double bytes, double budgetBytes)
    {
        if (heapStatsAvailable())
            addValue(what, bytes, budgetBytes, "B");
    }
    // A budget of infinity: shown only.
    void addValue(const QString& what, double value, double budget, const char* unit)
    {
        m_rows.push_back({what, value, budget, unit});
    }

    bool withinBudget() const
    {
        for (const Row& r : m_rows) {
            if (r.value > r.budget)
                return false;
        }
        return true;
    }

    void print() const
    {
        std::fprintf(stderr, "\n=== %s ===\n", qPrintable(m_title));
        for (const Row& r : m_rows) {
            if (std::isinf(r.budget))
                std::fprintf(stderr, "  %-48s %10.1f %s\n", qPrintable(r.step), r.value, r.unit);
            else
                std::fprintf(stderr, "  %-48s %10.1f %-5s (budget %.1f)%s\n", qPrintable(r.step), r.value,
                             r.unit, r.budget, r.value > r.budget ? "  OVER" : "");
        }
    }

private:
    struct Row
    {
        QString step;
        double value;
        double budget;
        const char* unit;
    };
    QString m_title;
    QList<Row> m_rows;
};

} // namespace s3fm::perf
