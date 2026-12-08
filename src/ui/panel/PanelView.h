#pragma once

#include <QPersistentModelIndex>
#include <QTreeView>

#include <functional>

namespace s3fm {

// File list view with Commander-style keyboard behaviour:
//  * moving the cursor does not change the selection (Shift+arrows still extend it)
//  * Insert toggles the current row and moves down, Space toggles it in place (and asks
//    for the size of a folder: spacePressed())
//  * Enter opens, Backspace goes up, Tab asks to switch panels
// Mouse selection behaves like a normal desktop list.
//
// Drag and drop (task 10.7) is decided by the owner through the hooks below; the view starts
// drags, highlights the row a drop would go into and auto-scrolls.
class PanelView : public QTreeView
{
    Q_OBJECT

public:
    // Data for a drag of the selection (nullptr: nothing to drag) and the actions it allows.
    using DragFactory = std::function<QMimeData*(Qt::DropActions* actions)>;
    // The action a drop of `mime` on `index` (invalid: empty area) would take, or
    // Qt::IgnoreAction to refuse; `highlight` says whether `index` is the target row.
    using DropCheck = std::function<Qt::DropAction(const QMimeData* mime, const QModelIndex& index,
                                                   Qt::DropActions possible, Qt::DropAction proposed,
                                                   bool* highlight)>;
    // Performs an accepted drop.
    using DropHandler = std::function<void(const QMimeData* mime, const QModelIndex& index, Qt::DropAction action)>;

    explicit PanelView(QWidget* parent = nullptr);

    void setDragFactory(DragFactory factory) { m_dragFactory = std::move(factory); }
    void setDropHooks(DropCheck check, DropHandler handler)
    {
        m_dropCheck = std::move(check);
        m_dropHandler = std::move(handler);
    }
    // Row highlighted as the drop target during a drag (invalid: none).
    QModelIndex dropTargetIndex() const { return m_dropTarget; }

    void toggleCurrentSelection(bool moveDown);

    // The frame is highlighted (drawn as focused) while this is the panel that actions act on,
    // whether or not it has the keyboard focus, and never just because the mouse is over it.
    void setHighlighted(bool highlighted);
    bool isHighlighted() const { return m_highlighted; }

Q_SIGNALS:
    void openRequested(const QModelIndex& index);
    void upRequested();
    void switchPanelRequested();
    // Left/Right arrow: make the panel on that side the active one.
    void sideRequested(Qt::Edge side);
    void focusReceived();
    // Space toggled the selection of `index` (the current row).
    void spacePressed(const QModelIndex& index);
    // A drag started here has ended (`mime` is about to be deleted).
    void dragFinished(QMimeData* mime, Qt::DropAction result);

protected:
    void initStyleOption(QStyleOptionFrame* option) const override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    bool focusNextPrevChild(bool next) override;
    void startDrag(Qt::DropActions supportedActions) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void drawRow(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
    bool checkDrop(QDropEvent* event);
    void setDropTarget(const QModelIndex& index);

    DragFactory m_dragFactory;
    DropCheck m_dropCheck;
    DropHandler m_dropHandler;
    QPersistentModelIndex m_dropTarget;
    bool m_highlighted = false;
};

} // namespace s3fm
