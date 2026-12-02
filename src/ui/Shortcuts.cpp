#include "ui/Shortcuts.h"

#include <QCoreApplication>
#include <QSettings>

namespace s3fm {

namespace {

struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::Shortcuts)
};

constexpr QLatin1StringView kGroup("shortcuts");

QList<QKeySequence> withoutEmpty(const QList<QKeySequence>& list)
{
    QList<QKeySequence> out;
    for (const QKeySequence& k : list) {
        if (!k.isEmpty() && !out.contains(k))
            out.push_back(k);
    }
    return out;
}

} // namespace

ShortcutMap loadShortcutOverrides(QSettings& settings)
{
    ShortcutMap out;
    settings.beginGroup(kGroup);
    const QStringList keys = settings.childKeys();
    for (const QString& name : keys) {
        const QString text = settings.value(name).toString();
        out.insert(name, withoutEmpty(QKeySequence::listFromString(text, QKeySequence::PortableText)));
    }
    settings.endGroup();
    return out;
}

void saveShortcutOverrides(QSettings& settings, const ShortcutMap& shortcuts, const ShortcutMap& defaults)
{
    settings.remove(kGroup);
    settings.beginGroup(kGroup);
    for (auto it = shortcuts.cbegin(); it != shortcuts.cend(); ++it) {
        const QList<QKeySequence> keys = withoutEmpty(it.value());
        if (keys == withoutEmpty(defaults.value(it.key())))
            continue;
        settings.setValue(it.key(), QKeySequence::listToString(keys, QKeySequence::PortableText));
    }
    settings.endGroup();
}

ShortcutMap resolveShortcuts(const ShortcutMap& defaults, const ShortcutMap& overrides)
{
    ShortcutMap out;
    for (auto it = defaults.cbegin(); it != defaults.cend(); ++it)
        out.insert(it.key(), withoutEmpty(it.value()));
    QList<QKeySequence> taken;
    for (auto it = overrides.cbegin(); it != overrides.cend(); ++it) {
        if (!defaults.contains(it.key()))
            continue; // a command that no longer exists
        QList<QKeySequence> keys;
        for (const QKeySequence& k : withoutEmpty(it.value())) {
            if (shortcutProblem(k).isEmpty())
                keys.push_back(k);
        }
        out.insert(it.key(), keys);
        taken += keys;
    }
    for (auto it = out.begin(); it != out.end(); ++it) {
        if (overrides.contains(it.key()))
            continue;
        it.value().removeIf([&taken](const QKeySequence& k) { return taken.contains(k); });
    }
    return out;
}

QString shortcutProblem(const QKeySequence& sequence)
{
    if (sequence.isEmpty())
        return {};
    if (sequence.count() > 1)
        return Tr::tr("Use a single key combination.");
    const QKeyCombination combination = sequence[0];
    const Qt::Key key = combination.key();
    const Qt::KeyboardModifiers mods = combination.keyboardModifiers() & ~Qt::KeypadModifier;
    if (key == Qt::Key_unknown || key == Qt::Key_Control || key == Qt::Key_Shift || key == Qt::Key_Alt ||
        key == Qt::Key_Meta)
        return Tr::tr("Press a key together with the modifiers.");
    if (mods == Qt::ControlModifier && (key == Qt::Key_PageUp || key == Qt::Key_PageDown))
        return Tr::tr("Ctrl+PgUp and Ctrl+PgDown open the parent and the current folder in the file list.");
    if (mods & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        return {};
    if ((key >= Qt::Key_F1 && key <= Qt::Key_F35) || key == Qt::Key_Delete)
        return {};
    return Tr::tr("Keys without Ctrl, Alt or Meta belong to the file list (typing a name jumps to it). "
                  "Use a function key or add a modifier.");
}

QString shortcutOwner(const ShortcutMap& shortcuts, const QKeySequence& sequence, const QString& except)
{
    if (sequence.isEmpty())
        return {};
    for (auto it = shortcuts.cbegin(); it != shortcuts.cend(); ++it) {
        if (it.key() != except && it.value().contains(sequence))
            return it.key();
    }
    return {};
}

} // namespace s3fm
