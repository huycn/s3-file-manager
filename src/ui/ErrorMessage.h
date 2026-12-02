#pragma once

#include "core/Error.h"

#include <QString>

#include <functional>
#include <memory>

class QMessageBox;
class QWidget;

namespace s3fm {

// How failures reach the user (task 11.1). Every function here also writes the error with
// its technical details to the log (category s3fm.ui, warning), so the Log dock and
// stderr have the request ids even when the message was short.

// Writes "<context>: <message> | <technical details>" to the log.
void logError(const QString& context, const Error& error);

// A warning box: `text` (or the error's message) as the main text, the error's message and
// errorHint() below it, and the technical details (code, S3 error, request ids) under
// "Show Details…". A "Copy Details" button copies all of it without closing the box.
std::unique_ptr<QMessageBox> createErrorBox(QWidget* parent, const QString& title, const QString& text,
                                            const Error& error);

// Logs `error` and shows createErrorBox() modally.
void showErrorMessage(QWidget* parent, const QString& title, const QString& text, const Error& error);
inline void showErrorMessage(QWidget* parent, const QString& title, const Error& error)
{
    showErrorMessage(parent, title, QString(), error);
}

// Text for an inline status label: the one-line error, then the hint on its own line.
QString errorLabelText(const Error& error);
// Logs `error` under `context` and returns errorLabelText(), for errors shown inline.
QString inlineErrorText(const QString& context, const Error& error);

// Everything about an error as plain text: title, text, message, hint, details.
QString errorReport(const QString& title, const QString& text, const Error& error);

// Tests: called instead of showing the box (nullptr restores the box).
using ErrorMessageObserver =
    std::function<void(const QString& title, const QString& text, const Error& error)>;
void setErrorMessageObserver(ErrorMessageObserver observer);

} // namespace s3fm
