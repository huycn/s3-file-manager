#include "ui/panel/PanelView.h"

#include "models/EntryListModel.h"
#include "models/IconCache.h"
#include "ui/RowDelegate.h"
#include "ui/panel/EntryMimeData.h"

#include <QDrag>
#include <QDropEvent>
#include <QHeaderView>
#include <QKeyEvent>
#include <QMimeData>
#include <QPainter>
#include <QStyleOptionFrame>

#include <utility>

namespace s3fm {

namespace {

// Names lose their middle (the extension stays visible); the other columns (type, storage
// class, comparison) read better cut at the end.
class PanelDelegate final : public RowDelegate
{
public:
    using RowDelegate::RowDelegate;

protected:
    void initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const override
    {
        RowDelegate::initStyleOption(option, index);
        if (index.column() != EntryListModel::NameColumn)
            option->textElideMode = Qt::ElideRight;
    }
};

} // namespace

PanelView::PanelView(QWidget* parent) : QTreeView(parent)
{
    setRootIsDecorated(false);
    setItemsExpandable(false);
    setUniformRowHeights(true);
    setItemDelegate(new PanelDelegate(this));
    setAllColumnsShowFocus(true);
    setSortingEnabled(true);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setTextElideMode(Qt::ElideMiddle);
    setAlternatingRowColors(false);
    header()->setStretchLastSection(false);
    header()->setSectionsMovable(true);
    setDragDropMode(QAbstractItemView::DragDrop);
    setDefaultDropAction(Qt::CopyAction);
    setDropIndicatorShown(false); // the target row is outlined instead (drawRow)
    viewport()->setAcceptDrops(true);
    connect(this, &QTreeView::doubleClicked, this, &PanelView::openRequested);
}

void PanelView::toggleCurrentSelection(bool moveDown)
{
    const QModelIndex current = currentIndex();
    if (!current.isValid())
        return;
    selectionModel()->select(current, QItemSelectionModel::Toggle | QItemSelectionModel::Rows);
    if (moveDown) {
        const QModelIndex next = current.siblingAtRow(current.row() + 1);
        if (next.isValid())
            selectionModel()->setCurrentIndex(next, QItemSelectionModel::NoUpdate);
    }
}

void PanelView::keyPressEvent(QKeyEvent* event)
{
    const auto mods = event->modifiers() & ~Qt::KeypadModifier;
    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (mods == Qt::NoModifier) {
            Q_EMIT openRequested(currentIndex());
            return;
        }
        break;
    case Qt::Key_Backspace:
        if (mods == Qt::NoModifier) {
            Q_EMIT upRequested();
            return;
        }
        break;
    case Qt::Key_PageUp:
        if (mods == Qt::ControlModifier) {
            Q_EMIT upRequested();
            return;
        }
        break;
    case Qt::Key_PageDown:
        if (mods == Qt::ControlModifier) {
            Q_EMIT openRequested(currentIndex());
            return;
        }
        break;
    case Qt::Key_Insert:
        if (mods == Qt::NoModifier) {
            toggleCurrentSelection(true);
            return;
        }
        break;
    case Qt::Key_Space:
        if (mods == Qt::NoModifier) {
            toggleCurrentSelection(false);
            Q_EMIT spacePressed(currentIndex());
            return;
        }
        break;
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
        Q_EMIT switchPanelRequested();
        return;
    case Qt::Key_Left:
    case Qt::Key_Right:
        // Plain: activate the panel on that side (in a list of whole rows they would only move an
        // invisible column cursor). Alt: Back/Forward without history, whose disabled shortcut
        // must not scroll the list either.
        if (mods == Qt::NoModifier) {
            Q_EMIT sideRequested(event->key() == Qt::Key_Left ? Qt::LeftEdge : Qt::RightEdge);
            return;
        }
        if (mods == Qt::AltModifier)
            return;
        break;
    default:
        break;
    }
    QTreeView::keyPressEvent(event);
}

void PanelView::initStyleOption(QStyleOptionFrame* option) const
{
    QTreeView::initStyleOption(option);
    // The frame does not react to the mouse (the rows still do): only the active panel is
    // highlighted. Hover stays on for the view, as Breeze only highlights frames of widgets with it.
    option->state &= ~QStyle::State_MouseOver;
    option->state.setFlag(QStyle::State_HasFocus, m_highlighted);
}

void PanelView::setHighlighted(bool highlighted)
{
    if (m_highlighted == highlighted)
        return;
    m_highlighted = highlighted;
    update();
    viewport()->update(); // the outline of ".."
}

void PanelView::focusInEvent(QFocusEvent* event)
{
    QTreeView::focusInEvent(event);
    Q_EMIT focusReceived();
}

void PanelView::mousePressEvent(QMouseEvent* event)
{
    QTreeView::mousePressEvent(event);
    // A plain click on empty space deselects everything (QTreeView) and leaves no row under the
    // cursor either, so nothing is a target any more.
    if ((event->button() == Qt::LeftButton || event->button() == Qt::RightButton) && !(event->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier)) &&
        !indexAt(event->position().toPoint()).isValid())
        selectionModel()->setCurrentIndex(QModelIndex(), QItemSelectionModel::Clear);
    Q_EMIT focusReceived();
}

void PanelView::startDrag(Qt::DropActions supportedActions)
{
    Q_UNUSED(supportedActions)
    if (!m_dragFactory)
        return;
    Qt::DropActions actions = Qt::CopyAction;
    QMimeData* mime = m_dragFactory(&actions);
    if (!mime)
        return;
    auto* drag = new QDrag(this); // deleted by Qt after exec()
    drag->setMimeData(mime);
    if (auto* entries = qobject_cast<EntryMimeData*>(mime)) {
        entries->setDialogParent(window());
        // Leaving our windows: probably a drop on another application, so start downloading.
        connect(drag, &QDrag::targetChanged, entries, [entries](QObject* target) {
            if (!target)
                entries->startExport();
        });
        if (!entries->entries().isEmpty()) {
            const int size = style()->pixelMetric(QStyle::PM_LargeIconSize);
            const qreal dpr = devicePixelRatioF();
            QPixmap pixmap =
                IconCache::instance().iconFor(entries->entries().first()).pixmap(QSize(size, size), dpr);
            if (entries->entries().size() > 1) {
                const QString count = QString::number(entries->entries().size());
                // Sizes below are logical; the pixmap has the screen's device pixel ratio.
                QPixmap badged((QSizeF(size + size / 2, size) * dpr).toSize());
                badged.setDevicePixelRatio(dpr);
                badged.fill(Qt::transparent);
                QPainter p(&badged);
                p.drawPixmap(0, 0, pixmap);
                QFont f = font();
                f.setBold(true);
                p.setFont(f);
                const QRect badge(QPoint(size / 2, 0), QSize(size, size / 2));
                p.setPen(Qt::NoPen);
                p.setBrush(palette().highlight());
                p.drawRoundedRect(badge, 6, 6);
                p.setPen(palette().highlightedText().color());
                p.drawText(badge, Qt::AlignCenter, count);
                p.end();
                pixmap = std::move(badged);
            }
            drag->setPixmap(pixmap);
        }
    }
    const Qt::DropAction result = drag->exec(actions, Qt::CopyAction);
    Q_EMIT dragFinished(mime, result);
}

bool PanelView::checkDrop(QDropEvent* event)
{
    const QModelIndex index = indexAt(event->position().toPoint()).siblingAtColumn(0);
    bool highlight = false;
    const Qt::DropAction action =
        m_dropCheck ? m_dropCheck(event->mimeData(), index, event->possibleActions(), event->proposedAction(), &highlight)
                    : Qt::IgnoreAction;
    setDropTarget(highlight && action != Qt::IgnoreAction ? index : QModelIndex());
    if (action == Qt::IgnoreAction) {
        event->ignore();
        return false;
    }
    event->setDropAction(action);
    event->accept();
    return true;
}

void PanelView::setDropTarget(const QModelIndex& index)
{
    if (QModelIndex(m_dropTarget) == index)
        return;
    m_dropTarget = index;
    viewport()->update();
}

void PanelView::dragEnterEvent(QDragEnterEvent* event)
{
    if (!m_dropCheck) {
        event->ignore();
        return;
    }
    setState(DraggingState);
    if (!checkDrop(event)) {
        // Not here, but maybe over another row: keep receiving move events.
        const QMimeData* mime = event->mimeData();
        if (mime->hasFormat(EntryMimeData::entriesFormat()) || mime->hasUrls())
            event->accept();
    }
}

void PanelView::dragMoveEvent(QDragMoveEvent* event)
{
    QTreeView::dragMoveEvent(event); // auto-scroll near the edges
    checkDrop(event);
}

void PanelView::dragLeaveEvent(QDragLeaveEvent* event)
{
    QTreeView::dragLeaveEvent(event);
    setDropTarget({});
}

void PanelView::dropEvent(QDropEvent* event)
{
    const bool accepted = checkDrop(event);
    const QModelIndex index = indexAt(event->position().toPoint()).siblingAtColumn(0);
    setDropTarget({});
    stopAutoScroll();
    setState(NoState);
    if (accepted && m_dropHandler)
        m_dropHandler(event->mimeData(), index, event->dropAction());
}

void PanelView::drawRow(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QTreeView::drawRow(painter, option, index);
    // ".." is never selected, so outline it while it is the current row of the active panel:
    // Enter then opens the parent folder. (Styles such as Breeze draw no focus rectangle on rows.)
    if (m_highlighted && index.row() == currentIndex().row() &&
        index.siblingAtColumn(0).data(EntryListModel::IsParentRole).toBool()) {
        // 1 px inside the row like Breeze's selection box, with the corner radius of its frames
        // and buttons (5 px; the pen runs along the inside edge).
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(palette().color(QPalette::Active, QPalette::Highlight), 1));
        painter->setBrush(Qt::NoBrush);
        painter->drawRoundedRect(QRectF(option.rect).adjusted(1.5, 1.5, -1.5, -1.5), 4.5, 4.5);
        painter->restore();
    }
    if (!m_dropTarget.isValid() || index.row() != m_dropTarget.row())
        return;
    painter->save();
    painter->setPen(QPen(palette().color(QPalette::Highlight), 2));
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(QRectF(option.rect).adjusted(1, 1, -1, -1));
    painter->restore();
}

bool PanelView::focusNextPrevChild(bool next)
{
    Q_UNUSED(next)
    return false; // Tab is handled in keyPressEvent
}

} // namespace s3fm
