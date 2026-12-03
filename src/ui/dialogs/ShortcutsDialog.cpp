#include "ui/dialogs/ShortcutsDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <utility>

namespace s3fm {

namespace {

enum Column
{
    CommandColumn,
    MenuColumn,
    KeysColumn
};

constexpr int IdRole = Qt::UserRole;

QString keysText(const QList<QKeySequence>& keys)
{
    QStringList parts;
    for (const QKeySequence& k : keys)
        parts.push_back(k.toString(QKeySequence::NativeText));
    return parts.join(QStringLiteral(", "));
}

} // namespace

ShortcutsDialog::ShortcutsDialog(const QList<Command>& commands, const ShortcutMap& current,
                                 const QList<FixedKey>& fixed, QWidget* parent)
    : QDialog(parent), m_commands(commands), m_shortcuts(current), m_fixed(fixed)
{
    setWindowTitle(tr("Keyboard Shortcuts"));
    resize(720, 560);
    for (const Command& c : commands) {
        m_defaults.insert(c.id, c.defaults);
        if (!m_shortcuts.contains(c.id))
            m_shortcuts.insert(c.id, c.defaults);
    }

    auto* layout = new QVBoxLayout(this);
    m_filter = new QLineEdit(this);
    m_filter->setPlaceholderText(tr("Search commands or keys"));
    m_filter->setAccessibleName(tr("Search commands or keys"));
    m_filter->setClearButtonEnabled(true);
    layout->addWidget(m_filter);

    m_list = new QTreeWidget(this);
    m_list->setAccessibleName(tr("Commands"));
    m_list->setColumnCount(3);
    m_list->setHeaderLabels({tr("Command"), tr("Menu"), tr("Shortcuts")});
    m_list->setRootIsDecorated(false);
    m_list->setUniformRowHeights(true);
    m_list->setAllColumnsShowFocus(true);
    m_list->header()->setSectionResizeMode(CommandColumn, QHeaderView::Stretch);
    m_list->header()->setSectionResizeMode(MenuColumn, QHeaderView::ResizeToContents);
    m_list->header()->setSectionResizeMode(KeysColumn, QHeaderView::ResizeToContents);
    m_list->header()->setStretchLastSection(false);
    layout->addWidget(m_list, 1);

    auto* form = new QFormLayout;
    m_commandLabel = new QLabel(this);
    QFont bold = m_commandLabel->font();
    bold.setBold(true);
    m_commandLabel->setFont(bold);
    form->addRow(m_commandLabel);
    m_primary = new QKeySequenceEdit(this);
    m_primary->setMaximumSequenceLength(1);
    m_primary->setClearButtonEnabled(true);
    form->addRow(tr("&Shortcut:"), m_primary);
    m_alternative = new QKeySequenceEdit(this);
    m_alternative->setMaximumSequenceLength(1);
    m_alternative->setClearButtonEnabled(true);
    form->addRow(tr("&Alternative:"), m_alternative);
    m_reset = new QPushButton(tr("&Default"), this);
    m_reset->setToolTip(tr("Use the default shortcuts of this command"));
    form->addRow(QString(), m_reset);
    layout->addLayout(form);
    m_message = new QLabel(this);
    m_message->setWordWrap(true);
    m_message->setTextFormat(Qt::PlainText);
    layout->addWidget(m_message);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QPushButton* resetAllButton = buttons->addButton(tr("&Reset All"), QDialogButtonBox::ResetRole);
    connect(resetAllButton, &QPushButton::clicked, this, &ShortcutsDialog::resetAll);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_filter, &QLineEdit::textChanged, this, &ShortcutsDialog::applyFilter);
    connect(m_list, &QTreeWidget::currentItemChanged, this, [this] {
        m_message->clear();
        showCurrent();
    });
    for (int slot : {0, 1}) {
        QKeySequenceEdit* edit = slot == 0 ? m_primary : m_alternative;
        connect(edit, &QKeySequenceEdit::editingFinished, this, [this, slot, edit] {
            if (!m_updating)
                assign(slot, edit->keySequence());
        });
        connect(edit, &QKeySequenceEdit::keySequenceChanged, this, [this, slot](const QKeySequence& k) {
            if (!m_updating && k.isEmpty()) // the clear button
                assign(slot, k);
        });
    }
    connect(m_reset, &QPushButton::clicked, this, &ShortcutsDialog::resetCurrent);

    rebuild();
    m_filter->setFocus();
}

QString ShortcutsDialog::commandText(const QString& id) const
{
    for (const Command& c : m_commands) {
        if (c.id == id)
            return c.text;
    }
    return id;
}

void ShortcutsDialog::rebuild()
{
    const QString selected = currentId();
    m_list->clear();
    for (const Command& c : std::as_const(m_commands)) {
        auto* item = new QTreeWidgetItem(m_list, {c.text, c.category, QString()});
        item->setIcon(CommandColumn, c.icon);
        item->setData(CommandColumn, IdRole, c.id);
        updateItem(item);
    }
    for (const FixedKey& f : std::as_const(m_fixed)) {
        auto* item = new QTreeWidgetItem(m_list, {f.text, tr("File list"), f.keys});
        item->setFlags(Qt::ItemIsEnabled); // listed, not editable
        item->setToolTip(CommandColumn, tr("Built into the file list; cannot be changed"));
        item->setForeground(CommandColumn, palette().brush(QPalette::Disabled, QPalette::Text));
    }
    applyFilter(m_filter->text());
    if (!selected.isEmpty())
        selectCommand(selected);
    else
        showCurrent();
}

void ShortcutsDialog::updateItem(QTreeWidgetItem* item)
{
    const QString id = item->data(CommandColumn, IdRole).toString();
    const QList<QKeySequence> keys = m_shortcuts.value(id);
    item->setText(KeysColumn, keysText(keys));
    QFont font = item->font(CommandColumn);
    font.setBold(keys != m_defaults.value(id)); // changed by the user
    for (int c = 0; c < m_list->columnCount(); ++c)
        item->setFont(c, font);
    if (font.bold())
        item->setToolTip(KeysColumn, tr("Default: %1").arg(keysText(m_defaults.value(id))));
    else
        item->setToolTip(KeysColumn, QString());
}

void ShortcutsDialog::applyFilter(const QString& text)
{
    const QString needle = text.trimmed();
    for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
        QTreeWidgetItem* item = m_list->topLevelItem(i);
        const QString hay = item->text(CommandColumn) + u' ' + item->text(MenuColumn) + u' ' + item->text(KeysColumn);
        item->setHidden(!needle.isEmpty() && !hay.contains(needle, Qt::CaseInsensitive));
    }
    QTreeWidgetItem* current = m_list->currentItem();
    if (!current || current->isHidden()) {
        for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
            QTreeWidgetItem* item = m_list->topLevelItem(i);
            if (!item->isHidden() && (item->flags() & Qt::ItemIsSelectable)) {
                m_list->setCurrentItem(item);
                return;
            }
        }
        m_list->setCurrentItem(nullptr);
    }
}

QString ShortcutsDialog::currentId() const
{
    const QTreeWidgetItem* item = m_list->currentItem();
    return item ? item->data(CommandColumn, IdRole).toString() : QString();
}

void ShortcutsDialog::selectCommand(const QString& id)
{
    for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
        QTreeWidgetItem* item = m_list->topLevelItem(i);
        if (item->data(CommandColumn, IdRole).toString() == id) {
            m_list->setCurrentItem(item);
            m_list->scrollToItem(item);
            showCurrent();
            return;
        }
    }
}

void ShortcutsDialog::showCurrent()
{
    m_updating = true;
    const QString id = currentId();
    const QList<QKeySequence> keys = m_shortcuts.value(id);
    m_commandLabel->setText(id.isEmpty() ? tr("Select a command to change its shortcuts.") : commandText(id));
    m_primary->setKeySequence(keys.value(0));
    m_alternative->setKeySequence(keys.value(1));
    for (QWidget* w : {static_cast<QWidget*>(m_primary), static_cast<QWidget*>(m_alternative),
                       static_cast<QWidget*>(m_reset)})
        w->setEnabled(!id.isEmpty());
    m_updating = false;
}

ShortcutsDialog::~ShortcutsDialog()
{
    // A key edit with focus finishes editing when the dialog goes away (focus out); its
    // handler must not run on members that are already destroyed.
    for (QKeySequenceEdit* edit : {m_primary, m_alternative})
        disconnect(edit, nullptr, this, nullptr);
}

bool ShortcutsDialog::assign(int slot, const QKeySequence& sequence)
{
    const QString id = currentId();
    if (id.isEmpty())
        return false;
    if (const QString problem = shortcutProblem(sequence); !problem.isEmpty()) {
        m_message->setText(tr("%1 cannot be used: %2").arg(sequence.toString(QKeySequence::NativeText), problem));
        showCurrent();
        return false;
    }
    QList<QKeySequence> keys = m_shortcuts.value(id);
    if (keys.value(slot) == sequence)
        return true;
    if (const QString owner = shortcutOwner(m_shortcuts, sequence, id); !owner.isEmpty()) {
        const QString question = tr("%1 is used by \"%2\". Use it for \"%3\" instead?")
                                     .arg(sequence.toString(QKeySequence::NativeText), commandText(owner),
                                          commandText(id));
        const bool yes = m_confirm ? m_confirm(question)
                                   : QMessageBox::question(this, windowTitle(), question) == QMessageBox::Yes;
        if (!yes) {
            showCurrent();
            return false;
        }
        m_shortcuts[owner].removeAll(sequence);
        for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
            if (m_list->topLevelItem(i)->data(CommandColumn, IdRole).toString() == owner)
                updateItem(m_list->topLevelItem(i));
        }
    }
    QKeySequence main = keys.value(0);
    QKeySequence alternative = keys.value(1);
    (slot == 0 ? main : alternative) = sequence;
    if (alternative == main)
        alternative = QKeySequence();
    QList<QKeySequence> updated;
    for (const QKeySequence& k : {main, alternative}) {
        if (!k.isEmpty())
            updated.push_back(k);
    }
    updated += keys.mid(2);
    m_shortcuts[id] = std::move(updated);
    m_message->clear();
    if (QTreeWidgetItem* item = m_list->currentItem())
        updateItem(item);
    showCurrent();
    return true;
}

void ShortcutsDialog::resetCurrent()
{
    const QString id = currentId();
    if (id.isEmpty())
        return;
    const QList<QKeySequence> defaults = m_defaults.value(id);
    m_shortcuts[id].clear();
    for (qsizetype i = 0; i < defaults.size(); ++i) {
        if (i < 2)
            assign(int(i), defaults[i]);
        else
            m_shortcuts[id].push_back(defaults[i]);
    }
    if (QTreeWidgetItem* item = m_list->currentItem())
        updateItem(item);
    showCurrent();
}

void ShortcutsDialog::resetAll()
{
    m_shortcuts = m_defaults;
    m_message->clear();
    rebuild();
}

} // namespace s3fm
