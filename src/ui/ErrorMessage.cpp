#include "ui/ErrorMessage.h"

#include "core/Logging.h"

#include <QApplication>
#include <QClipboard>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>

namespace s3fm {

namespace {

struct Tr
{
    Q_DECLARE_TR_FUNCTIONS(s3fm::ErrorMessage)
};

ErrorMessageObserver& observer()
{
    static ErrorMessageObserver o;
    return o;
}

QString singleLine(const QString& text)
{
    QString out = text;
    out.replace(u'\n', QStringLiteral(" | "));
    return out;
}

} // namespace

void logError(const QString& context, const Error& error)
{
    if (error.isCancelled())
        return;
    QString line;
    if (context.isEmpty())
        line = error.message;
    else if (error.message.isEmpty() || context.contains(error.message))
        line = context; // e.g. "Cannot open x: <message>"
    else
        line = QStringLiteral("%1: %2").arg(context, error.message);
    line += QStringLiteral(" | ") + singleLine(error.technicalDetails());
    qCWarning(lcUi).noquote() << line;
}

std::unique_ptr<QMessageBox> createErrorBox(QWidget* parent, const QString& title, const QString& text,
                                            const Error& error)
{
    const QString main = text.isEmpty() ? error.message : text;
    auto box = std::make_unique<QMessageBox>(QMessageBox::Warning, title, main, QMessageBox::Close, parent);
    box->setTextFormat(Qt::PlainText);
    QStringList informative;
    if (!text.isEmpty() && !error.message.isEmpty() && !text.contains(error.message))
        informative.push_back(error.message);
    if (const QString hint = errorHint(error); !hint.isEmpty())
        informative.push_back(hint);
    box->setInformativeText(informative.join(QStringLiteral("\n\n")));
    box->setDetailedText(error.technicalDetails());
    box->setTextInteractionFlags(Qt::TextSelectableByMouse);

    auto* copy = new QPushButton(Tr::tr("&Copy Details"), box.get());
    box->addButton(copy, QMessageBox::ActionRole);
    copy->disconnect(); // keep the box open: QMessageBox closes on every button by default
    const QString report = errorReport(title, main, error);
    QObject::connect(copy, &QPushButton::clicked, copy, [report, copy] {
        QApplication::clipboard()->setText(report);
        copy->setText(Tr::tr("Copied"));
    });
    box->setDefaultButton(QMessageBox::Close);
    return box;
}

void showErrorMessage(QWidget* parent, const QString& title, const QString& text, const Error& error)
{
    logError(text.isEmpty() ? title : text, error);
    if (observer()) {
        observer()(title, text, error);
        return;
    }
    createErrorBox(parent, title, text, error)->exec();
}

QString errorLabelText(const Error& error)
{
    QString text = error.toString();
    if (const QString hint = errorHint(error); !hint.isEmpty())
        text += u'\n' + hint;
    return text;
}

QString inlineErrorText(const QString& context, const Error& error)
{
    logError(context, error);
    return errorLabelText(error);
}

QString errorReport(const QString& title, const QString& text, const Error& error)
{
    QStringList lines;
    if (!title.isEmpty())
        lines.push_back(title);
    if (!text.isEmpty() && text != error.message)
        lines.push_back(text);
    if (!error.message.isEmpty())
        lines.push_back(error.message);
    if (const QString hint = errorHint(error); !hint.isEmpty())
        lines.push_back(hint);
    lines.push_back(error.technicalDetails());
    return lines.join(u'\n');
}

void setErrorMessageObserver(ErrorMessageObserver o)
{
    observer() = std::move(o);
}

} // namespace s3fm
