#include "ui/dialogs/BookmarksDialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace s3fm {

namespace {

enum Column
{
    NameColumn,
    LocationColumn
};

} // namespace

BookmarksDialog::BookmarksDialog(const QList<Bookmark>& bookmarks, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Manage Bookmarks"));
    resize(640, 380);
    auto* layout = new QVBoxLayout(this);
    auto* intro = new QLabel(tr("Double-click a name or an address to change it."), this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto* row = new QHBoxLayout;
    m_list = new QTreeWidget(this);
    m_list->setAccessibleName(tr("Bookmarks"));
    m_list->setColumnCount(2);
    m_list->setHeaderLabels({tr("Name"), tr("Address")});
    m_list->setRootIsDecorated(false);
    m_list->setUniformRowHeights(true);
    m_list->setAllColumnsShowFocus(true);
    m_list->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed |
                            QAbstractItemView::SelectedClicked);
    m_list->header()->setStretchLastSection(true);
    m_list->header()->resizeSection(NameColumn, 200);
    for (const Bookmark& b : bookmarks) {
        auto* item = new QTreeWidgetItem(m_list, {b.name, b.location.displayString()});
        item->setFlags(item->flags() | Qt::ItemIsEditable);
    }
    if (m_list->topLevelItemCount() > 0)
        m_list->setCurrentItem(m_list->topLevelItem(0));
    row->addWidget(m_list, 1);

    auto* buttons = new QVBoxLayout;
    m_up = new QPushButton(tr("Move &Up"), this);
    m_down = new QPushButton(tr("Move &Down"), this);
    m_remove = new QPushButton(tr("&Remove"), this);
    connect(m_up, &QPushButton::clicked, this, [this] { moveCurrent(-1); });
    connect(m_down, &QPushButton::clicked, this, [this] { moveCurrent(1); });
    connect(m_remove, &QPushButton::clicked, this, &BookmarksDialog::removeCurrent);
    buttons->addWidget(m_up);
    buttons->addWidget(m_down);
    buttons->addWidget(m_remove);
    buttons->addStretch(1);
    row->addLayout(buttons);
    layout->addLayout(row, 1);

    auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(box, &QDialogButtonBox::accepted, this, &BookmarksDialog::accept);
    connect(box, &QDialogButtonBox::rejected, this, &BookmarksDialog::reject);
    layout->addWidget(box);

    connect(m_list, &QTreeWidget::currentItemChanged, this, &BookmarksDialog::updateButtons);
    updateButtons();
}

QList<Bookmark> BookmarksDialog::bookmarks() const
{
    QList<Bookmark> out;
    for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
        const QTreeWidgetItem* item = m_list->topLevelItem(i);
        out.push_back(Bookmark{item->text(NameColumn).trimmed(),
                               Location::fromString(item->text(LocationColumn).trimmed())});
    }
    return out;
}

void BookmarksDialog::moveCurrent(int delta)
{
    QTreeWidgetItem* item = m_list->currentItem();
    if (!item)
        return;
    const int from = m_list->indexOfTopLevelItem(item);
    const int to = from + delta;
    if (to < 0 || to >= m_list->topLevelItemCount())
        return;
    m_list->takeTopLevelItem(from);
    m_list->insertTopLevelItem(to, item);
    m_list->setCurrentItem(item);
    updateButtons();
}

void BookmarksDialog::removeCurrent()
{
    QTreeWidgetItem* item = m_list->currentItem();
    if (!item)
        return;
    const int index = m_list->indexOfTopLevelItem(item);
    delete m_list->takeTopLevelItem(index);
    if (m_list->topLevelItemCount() > 0)
        m_list->setCurrentItem(m_list->topLevelItem(qMin(index, m_list->topLevelItemCount() - 1)));
    updateButtons();
}

void BookmarksDialog::accept()
{
    for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
        QTreeWidgetItem* item = m_list->topLevelItem(i);
        const QString text = item->text(LocationColumn).trimmed();
        if (!Location::fromString(text).isValid()) {
            m_list->setCurrentItem(item, LocationColumn);
            QMessageBox::warning(this, windowTitle(),
                                 tr("\"%1\" is not a valid address. Use a local path or an s3:// address.")
                                     .arg(text));
            return;
        }
    }
    QDialog::accept();
}

void BookmarksDialog::updateButtons()
{
    QTreeWidgetItem* item = m_list->currentItem();
    const int index = item ? m_list->indexOfTopLevelItem(item) : -1;
    m_up->setEnabled(index > 0);
    m_down->setEnabled(index >= 0 && index + 1 < m_list->topLevelItemCount());
    m_remove->setEnabled(index >= 0);
}

} // namespace s3fm
