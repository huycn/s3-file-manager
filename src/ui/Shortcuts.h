#pragma once

#include <QHash>
#include <QKeySequence>
#include <QList>
#include <QString>

class QSettings;

namespace s3fm {

// Customizable shortcuts (task 10.8). Commands are identified by their action name
// ("copy", "newTab", …). Only the shortcuts that differ from the defaults are saved, in the
// "shortcuts" group as PortableText ("Ctrl+T; F5"); an empty value means "no shortcut".
using ShortcutMap = QHash<QString, QList<QKeySequence>>;

ShortcutMap loadShortcutOverrides(QSettings& settings);
// Writes the entries of `shortcuts` that differ from `defaults` and removes the others.
void saveShortcutOverrides(QSettings& settings, const ShortcutMap& shortcuts, const ShortcutMap& defaults);

// The shortcuts to use: defaults with the overrides applied. A key an override takes is
// removed from every other command, so no key is ever ambiguous (e.g. after a new version
// gives a default to a key the user already uses elsewhere).
ShortcutMap resolveShortcuts(const ShortcutMap& defaults, const ShortcutMap& overrides);

// Why `sequence` cannot be a command shortcut (empty: it can). Keys without Ctrl, Alt or
// Meta belong to the file list (type-to-find, Space, Insert, Tab…), except function keys
// and Delete; the panel's own Ctrl+PgUp/PgDn are reserved too.
QString shortcutProblem(const QKeySequence& sequence);

// The command using `sequence` in `shortcuts`, other than `except` (empty: none).
QString shortcutOwner(const ShortcutMap& shortcuts, const QKeySequence& sequence, const QString& except = {});

} // namespace s3fm
