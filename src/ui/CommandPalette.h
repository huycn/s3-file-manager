#pragma once

#include <QFrame>
#include <QIcon>
#include <QList>

#include <functional>

class QLineEdit;
class QTreeWidget;

namespace s3fm {

// Command palette (task 10.8, Ctrl+Shift+P): a search field over every command, bookmark,
// recent location and connection. Typing filters with fuzzyMatchScore() ("cmp pan" finds
// Compare Panels); Up/Down choose, Enter runs, Esc or a click outside closes. With an empty
// field, recently run items come first.
class CommandPalette : public QFrame
{
    Q_OBJECT

public:
    struct Item
    {
        QString id;       // stable key for "recently used" (e.g. "action:copy", "bookmark:<address>")
        QString text;     // what is matched and shown
        QString category; // shown before the text ("File: Copy")
        QString shortcut; // shown on the right
        QIcon icon;
        bool enabled = true;
        bool checkable = false;
        bool checked = false;
        std::function<void()> run;
    };

    explicit CommandPalette(QWidget* parent);

    // Shows the palette over the top of its parent with `items`; `recent` lists ids, most
    // recent first.
    void open(const QList<Item>& items, const QStringList& recent);
    // The item ids in the order shown (tests).
    QStringList shownIds() const;
    QLineEdit* field() const { return m_field; }
    // Runs the selected item (after closing; outside this event).
    void runCurrent();

Q_SIGNALS:
    // An item is about to run; the owner records it as recently used.
    void itemRun(const QString& id);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void refill(const QString& text);

    QLineEdit* m_field;
    QTreeWidget* m_list;
    QList<Item> m_items;
    QStringList m_recent;
};

} // namespace s3fm
