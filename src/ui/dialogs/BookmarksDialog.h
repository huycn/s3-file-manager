#pragma once

#include "core/Places.h"

#include <QDialog>

class QPushButton;
class QTreeWidget;

namespace s3fm {

// Manage Bookmarks (task 10.5): rename (F2 or double-click), change the address, reorder and
// remove bookmarks. Nothing changes until OK; OK refuses addresses that cannot be parsed.
class BookmarksDialog : public QDialog
{
    Q_OBJECT

public:
    explicit BookmarksDialog(const QList<Bookmark>& bookmarks, QWidget* parent = nullptr);

    QList<Bookmark> bookmarks() const;
    QTreeWidget* list() const { return m_list; }

    void moveCurrent(int delta);
    void removeCurrent();

    void accept() override;

private:
    void updateButtons();

    QTreeWidget* m_list;
    QPushButton* m_up;
    QPushButton* m_down;
    QPushButton* m_remove;
};

} // namespace s3fm
