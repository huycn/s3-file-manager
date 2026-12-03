#pragma once

#include "ui/Shortcuts.h"

#include <QDialog>
#include <QIcon>

class QKeySequenceEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

namespace s3fm {

// Help > Keyboard Shortcuts (task 10.8): every command with its shortcuts, searchable by
// name or key, editable (a main and an alternative key per command). Keys already used by
// another command are moved after a confirmation; keys the file list needs are refused
// (shortcutProblem()). The panel's own keys are listed at the end, read-only.
class ShortcutsDialog : public QDialog
{
    Q_OBJECT

public:
    struct Command
    {
        QString id;       // action name
        QString text;     // without '&' and '…'
        QString category; // menu title without '&' (empty: not in a menu)
        QIcon icon;
        QList<QKeySequence> defaults;
    };
    struct FixedKey
    {
        QString keys;
        QString text;
    };

    ShortcutsDialog(const QList<Command>& commands, const ShortcutMap& current, const QList<FixedKey>& fixed,
                    QWidget* parent = nullptr);
    ~ShortcutsDialog() override;

    ShortcutMap shortcuts() const { return m_shortcuts; }

    // Exposed for tests.
    QTreeWidget* list() const { return m_list; }
    QLineEdit* filter() const { return m_filter; }
    QKeySequenceEdit* primaryEdit() const { return m_primary; }
    QKeySequenceEdit* alternativeEdit() const { return m_alternative; }
    void selectCommand(const QString& id);
    // Sets key `slot` (0 main, 1 alternative) of the selected command, asking (`confirm`)
    // before taking it from another command. Returns false if refused.
    bool assign(int slot, const QKeySequence& sequence);
    void resetCurrent();
    void resetAll();
    void setConfirmer(std::function<bool(const QString& question)> confirm) { m_confirm = std::move(confirm); }

private:
    void rebuild();
    void applyFilter(const QString& text);
    void showCurrent();
    void updateItem(QTreeWidgetItem* item);
    QString currentId() const;
    QString commandText(const QString& id) const;

    QList<Command> m_commands;
    ShortcutMap m_shortcuts;
    ShortcutMap m_defaults;
    QList<FixedKey> m_fixed;
    std::function<bool(const QString&)> m_confirm;

    QLineEdit* m_filter;
    QTreeWidget* m_list;
    QLabel* m_commandLabel;
    QKeySequenceEdit* m_primary;
    QKeySequenceEdit* m_alternative;
    QPushButton* m_reset;
    QLabel* m_message;
    bool m_updating = false;
};

} // namespace s3fm
