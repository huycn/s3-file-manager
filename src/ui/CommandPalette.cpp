#include "ui/CommandPalette.h"

#include "core/FuzzyMatch.h"

#include <QApplication>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLineEdit>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace s3fm {

namespace {

enum Column
{
    TextColumn,
    CategoryColumn,
    ShortcutColumn
};

constexpr int IndexRole = Qt::UserRole;
constexpr int MaxShown = 200;

} // namespace

CommandPalette::CommandPalette(QWidget* parent) : QFrame(parent, Qt::Popup)
{
    setObjectName(QStringLiteral("commandPalette"));
    setFrameShape(QFrame::StyledPanel);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(4);
    m_field = new QLineEdit(this);
    m_field->setPlaceholderText(tr("Type a command, bookmark or folder"));
    m_field->setAccessibleName(tr("Command palette"));
    m_field->setClearButtonEnabled(true);
    m_field->installEventFilter(this);
    layout->addWidget(m_field);
    m_list = new QTreeWidget(this);
    m_list->setAccessibleName(tr("Matches"));
    m_list->setColumnCount(3);
    m_list->setHeaderHidden(true);
    m_list->setRootIsDecorated(false);
    m_list->setUniformRowHeights(true);
    m_list->setAllColumnsShowFocus(true);
    m_list->setFocusPolicy(Qt::NoFocus);
    m_list->setTextElideMode(Qt::ElideMiddle);
    m_list->header()->setStretchLastSection(false);
    m_list->header()->setSectionResizeMode(TextColumn, QHeaderView::Stretch);
    m_list->header()->setSectionResizeMode(CategoryColumn, QHeaderView::ResizeToContents);
    m_list->header()->setSectionResizeMode(ShortcutColumn, QHeaderView::ResizeToContents);
    layout->addWidget(m_list, 1);

    connect(m_field, &QLineEdit::textChanged, this, &CommandPalette::refill);
    connect(m_list, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item) {
        m_list->setCurrentItem(item);
        runCurrent();
    });
}

void CommandPalette::open(const QList<Item>& items, const QStringList& recent)
{
    m_items = items;
    m_recent = recent;
    m_field->clear();
    refill(QString());
    QWidget* owner = parentWidget();
    const int width = owner ? qBound(360, owner->width() * 3 / 5, 720) : 560;
    const int height = owner ? qBound(240, owner->height() / 2, 480) : 400;
    resize(width, height);
    if (owner)
        move(owner->mapToGlobal(QPoint((owner->width() - width) / 2, owner->height() / 12)));
    show();
    raise();
    activateWindow();
    m_field->setFocus();
}

void CommandPalette::refill(const QString& text)
{
    struct Scored
    {
        int index;
        int score;
    };
    QList<Scored> shown;
    const QString pattern = text.trimmed();
    for (qsizetype i = 0; i < m_items.size(); ++i) {
        const Item& item = m_items[i];
        const int recentIndex = int(m_recent.indexOf(item.id));
        int score = 0;
        if (!pattern.isEmpty()) {
            score = fuzzyMatchScore(pattern, item.text);
            const int withCategory = fuzzyMatchScore(pattern, item.category + u' ' + item.text);
            if (withCategory >= 0)
                score = qMax(score, withCategory - 100);
            if (score < 0)
                continue;
            if (recentIndex >= 0)
                score += qMax(0, 10 - recentIndex) * 20;
        } else if (recentIndex >= 0) {
            score = 1000 - recentIndex; // recently run first, then in menu order
        }
        shown.push_back({int(i), score});
    }
    std::stable_sort(shown.begin(), shown.end(), [](const Scored& a, const Scored& b) { return a.score > b.score; });
    if (shown.size() > MaxShown)
        shown.resize(MaxShown);

    m_list->clear();
    QTreeWidgetItem* first = nullptr;
    for (const Scored& s : std::as_const(shown)) {
        const Item& item = m_items[s.index];
        auto* row = new QTreeWidgetItem(m_list, {item.text, item.category, item.shortcut});
        row->setIcon(TextColumn, item.icon);
        row->setData(TextColumn, IndexRole, s.index);
        row->setTextAlignment(ShortcutColumn, Qt::AlignRight | Qt::AlignVCenter);
        row->setForeground(CategoryColumn, palette().brush(QPalette::Disabled, QPalette::Text));
        if (item.checkable)
            row->setCheckState(TextColumn, item.checked ? Qt::Checked : Qt::Unchecked);
        if (!item.enabled)
            row->setFlags(row->flags() & ~Qt::ItemIsEnabled);
        else if (!first)
            first = row;
    }
    m_list->setCurrentItem(first);
}

QStringList CommandPalette::shownIds() const
{
    QStringList ids;
    for (int i = 0; i < m_list->topLevelItemCount(); ++i)
        ids.push_back(m_items.value(m_list->topLevelItem(i)->data(TextColumn, IndexRole).toInt()).id);
    return ids;
}

void CommandPalette::runCurrent()
{
    const QTreeWidgetItem* row = m_list->currentItem();
    if (!row || !(row->flags() & Qt::ItemIsEnabled))
        return;
    const Item item = m_items.value(row->data(TextColumn, IndexRole).toInt());
    close();
    Q_EMIT itemRun(item.id);
    if (item.run)
        QTimer::singleShot(0, parentWidget() ? static_cast<QObject*>(parentWidget()) : qApp, item.run);
}

bool CommandPalette::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_field && event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        switch (key->key()) {
        case Qt::Key_Up:
        case Qt::Key_Down:
        case Qt::Key_PageUp:
        case Qt::Key_PageDown:
            QApplication::sendEvent(m_list, event);
            return true;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            runCurrent();
            return true;
        case Qt::Key_Escape:
            close();
            return true;
        default:
            break;
        }
    }
    return QFrame::eventFilter(watched, event);
}

} // namespace s3fm
