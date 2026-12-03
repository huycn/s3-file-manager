#pragma once

#include "core/Compare.h"

#include <QColor>
#include <QGuiApplication>
#include <QPalette>

#include <functional>

class QWidget;

namespace s3fm::theme {

// Colours that carry meaning (errors, warnings, compare marks), in a light and a dark
// variant chosen from the palette, so that they keep a contrast of at least 4.5:1 against
// the base and window colours of either (task 11.4).

// True if the palette has light text on a dark background.
bool isDark(const QPalette& palette = QGuiApplication::palette());

QColor errorText(const QPalette& palette = QGuiApplication::palette());
QColor warningText(const QPalette& palette = QGuiApplication::palette());
// An error banner: background and text.
QColor errorBannerBackground(const QPalette& palette = QGuiApplication::palette());
QColor errorBannerText(const QPalette& palette = QGuiApplication::palette());
// Compare column marks; invalid for CompareState::None.
QColor compareColor(CompareState state, const QPalette& palette = QGuiApplication::palette());

// Runs `apply` now and again whenever the application palette changes (the system switched
// between light and dark, or the colour scheme setting changed), for as long as `widget` lives.
void follow(QWidget* widget, const std::function<void(QWidget*)>& apply);

// Error colour for a label's text, following palette changes.
void useErrorText(QWidget* label);

// Applies the colour scheme setting ("system", "light" or "dark"; Qt 6.8+) and, on Windows,
// a style that can draw it (the default "windowsvista" style is always light).
void applyColorScheme(const QString& scheme);
QString colorSchemeSetting(); // from QSettings "ui/colorScheme", default "system"

} // namespace s3fm::theme
