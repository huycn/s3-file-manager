#pragma once

#include "core/LogBuffer.h"

#include <QAbstractTableModel>
#include <QDockWidget>
#include <QPointer>
#include <QSortFilterProxyModel>

class QComboBox;
class QLineEdit;
class QTreeView;

namespace s3fm {

// The entries of a LogBuffer as a table (time, level, category, message); follows the
// buffer as it grows and drops what the buffer dropped.
class LogModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column
    {
        TimeColumn,
        LevelColumn,
        CategoryColumn,
        MessageColumn,
        ColumnCount
    };
    static constexpr int SeverityRole = Qt::UserRole + 1;

    explicit LogModel(LogBuffer* buffer, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    const LogEntry& entry(int row) const { return m_entries.at(row); }
    QStringList categories() const;

Q_SIGNALS:
    void categoriesChanged();

private:
    void fetchNew();
    void reset();

    QPointer<LogBuffer> m_buffer;
    QList<LogEntry> m_entries;
    qint64 m_last = 0;
    QStringList m_categories;
};

class LogFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

    void setMinimumSeverity(int severity);
    void setCategory(const QString& category); // empty: all
    void setText(const QString& text);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    int m_minimumSeverity = 0;
    QString m_category;
    QString m_text;
};

// View > Log: the application log with filters by level, category and text, copy, save and
// clear (task 11.1).
class LogDock : public QDockWidget
{
    Q_OBJECT

public:
    explicit LogDock(LogBuffer* buffer, QWidget* parent = nullptr);

    // Levels offered in the filter, as minimum severities (see logSeverity()).
    void setMinimumSeverity(int severity);
    void setFilterText(const QString& text);
    void setCategory(const QString& category);

    // The rows passing the filters, oldest first; the selected ones (all when none is
    // selected) as text.
    QList<LogEntry> visibleEntries() const;
    QString selectedText() const;
    bool save(const QString& path) const;

    QTreeView* view() const { return m_view; }
    LogModel* model() const { return m_model; }

public Q_SLOTS:
    void copySelection();
    void saveAs();
    void clear();

private:
    void updateCategories();
    void scrollIfFollowing();

    LogBuffer* m_buffer;
    LogModel* m_model;
    LogFilterModel* m_filter;
    QTreeView* m_view;
    QComboBox* m_level;
    QComboBox* m_category;
    QLineEdit* m_text;
    bool m_follow = true;
};

} // namespace s3fm
