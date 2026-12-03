#include "ui/Theme.h"

#include "core/Logging.h"

#include <QApplication>
#include <QEvent>
#include <QPointer>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <QWidget>

namespace s3fm::theme {

namespace {

QColor pick(const QPalette& palette, QRgb light, QRgb dark)
{
    return QColor::fromRgb(isDark(palette) ? dark : light);
}

// Calls a function on ApplicationPaletteChange; deleted with the widget it watches.
class PaletteFollower : public QObject
{
public:
    PaletteFollower(QWidget* widget, std::function<void(QWidget*)> apply)
        : QObject(widget), m_widget(widget), m_apply(std::move(apply))
    {
        widget->installEventFilter(this);
        m_apply(widget);
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == m_widget && event->type() == QEvent::ApplicationPaletteChange && m_widget)
            m_apply(m_widget);
        return false;
    }

private:
    QPointer<QWidget> m_widget;
    std::function<void(QWidget*)> m_apply;
};

// The style the program started with; "windowsvista" is replaced by Fusion while the system is dark.
QString& originalStyle()
{
    static QString style;
    return style;
}

} // namespace

bool isDark(const QPalette& palette)
{
    return palette.color(QPalette::Window).lightness() < palette.color(QPalette::WindowText).lightness();
}

QColor errorText(const QPalette& palette)
{
    return pick(palette, 0xb3261e, 0xf2b8b5);
}

QColor warningText(const QPalette& palette)
{
    return pick(palette, 0x8a5300, 0xf6c05a);
}

QColor errorBannerBackground(const QPalette& palette)
{
    return pick(palette, 0xfde2e1, 0x5a1d1b);
}

QColor errorBannerText(const QPalette& palette)
{
    return pick(palette, 0x6b0d0d, 0xffdad6);
}

QColor compareColor(CompareState state, const QPalette& palette)
{
    switch (state) {
    case CompareState::Unique:
        return pick(palette, 0x1a62a8, 0x7db8f0);
    case CompareState::Newer:
        return pick(palette, 0x1f7a3a, 0x7fd18f);
    case CompareState::Older:
        return pick(palette, 0x8a5300, 0xf0b860);
    case CompareState::Different:
    case CompareState::Conflict:
        return pick(palette, 0xb3261e, 0xf2918c);
    case CompareState::Same:
        return palette.color(QPalette::Disabled, QPalette::Text);
    case CompareState::None:
        break;
    }
    return {};
}

void follow(QWidget* widget, const std::function<void(QWidget*)>& apply)
{
    new PaletteFollower(widget, apply);
}

void useErrorText(QWidget* label)
{
    follow(label, [](QWidget* w) {
        QPalette pal = w->palette();
        pal.setColor(QPalette::WindowText, errorText(QGuiApplication::palette()));
        w->setPalette(pal);
    });
}

void followSystemColorScheme()
{
    auto* app = qobject_cast<QApplication*>(QCoreApplication::instance());
    if (!app)
        return;
    QStyleHints* hints = QGuiApplication::styleHints();
    if (originalStyle().isEmpty()) {
        originalStyle() = QApplication::style()->name();
        QObject::connect(hints, &QStyleHints::colorSchemeChanged, app, [] { followSystemColorScheme(); });
    }
    // "windowsvista" cannot draw dark at all; Fusion takes the platform's dark palette.
    const bool vistaDark =
        hints->colorScheme() == Qt::ColorScheme::Dark && originalStyle() == u"windowsvista";
    const QString style = vistaDark ? QStringLiteral("fusion") : originalStyle();
    if (QApplication::style()->name() != style)
        QApplication::setStyle(QStyleFactory::create(style));
    qCDebug(lcUi) << "color scheme" << int(hints->colorScheme()) << "style" << style;
}

} // namespace s3fm::theme
