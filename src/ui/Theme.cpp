#include "ui/Theme.h"

#include "core/Logging.h"

#include <QApplication>
#include <QEvent>
#include <QFileInfo>
#include <QIcon>
#include <QPointer>
#include <QRegularExpression>
#include <QSettings>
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

// Dark palette for Fusion where the platform cannot switch by itself.
QPalette darkPalette()
{
    QPalette p;
    const QColor window(0x2d, 0x2d, 0x30), base(0x1e, 0x1e, 0x1e), text(0xe8, 0xe8, 0xe8),
        disabled(0x80, 0x80, 0x80), highlight(0x2f, 0x6f, 0xb5);
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, QColor(0x26, 0x26, 0x28));
    p.setColor(QPalette::ToolTipBase, window);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::PlaceholderText, QColor(0x9a, 0x9a, 0x9a));
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, QColor(0x3a, 0x3a, 0x3d));
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, QColor(0xff, 0x6b, 0x6b));
    p.setColor(QPalette::Light, QColor(0x50, 0x50, 0x54));
    p.setColor(QPalette::Midlight, QColor(0x44, 0x44, 0x48));
    p.setColor(QPalette::Mid, QColor(0x30, 0x30, 0x33));
    p.setColor(QPalette::Dark, QColor(0x1a, 0x1a, 0x1c));
    p.setColor(QPalette::Shadow, Qt::black);
    p.setColor(QPalette::Highlight, highlight);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link, QColor(0x6c, 0xb4, 0xff));
    p.setColor(QPalette::LinkVisited, QColor(0xb4, 0x9c, 0xff));
    for (QPalette::ColorRole r : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, r, disabled);
    p.setColor(QPalette::Disabled, QPalette::Highlight, QColor(0x50, 0x50, 0x54));
    return p;
}

struct Original
{
    bool saved = false;
    QString style;           // the style the program started with
    QString iconTheme;       // and its icon theme
    bool ownPalette = false; // we set darkPalette() or a standard palette
    QString scheme = QStringLiteral("system");
};
Original& original()
{
    static Original o;
    return o;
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

QString colorSchemeSetting()
{
    return QSettings().value(QStringLiteral("ui/colorScheme"), QStringLiteral("system")).toString();
}

void applyColorScheme(const QString& scheme)
{
    auto* app = qobject_cast<QApplication*>(QCoreApplication::instance());
    if (!app)
        return;
    Original& o = original();
    QStyleHints* hints = QGuiApplication::styleHints();
    if (!o.saved) {
        o.saved = true;
        o.style = QApplication::style()->name();
        o.iconTheme = QIcon::themeName();
        // Following the system: the desktop switched between light and dark.
        QObject::connect(hints, &QStyleHints::colorSchemeChanged, app, [] {
            if (original().scheme == u"system")
                applyColorScheme(original().scheme);
        });
    }
    o.scheme = scheme;
    const Qt::ColorScheme wanted = scheme == u"dark"    ? Qt::ColorScheme::Dark
                                   : scheme == u"light" ? Qt::ColorScheme::Light
                                                        : Qt::ColorScheme::Unknown;
    if (wanted == Qt::ColorScheme::Unknown)
        hints->unsetColorScheme();
    else
        hints->setColorScheme(wanted);

    // Platforms that cannot switch on request (most Linux desktops) keep their scheme: use
    // Fusion with our own palette there. "windowsvista" cannot draw dark at all.
    const Qt::ColorScheme effective = hints->colorScheme();
    const bool forced = wanted != Qt::ColorScheme::Unknown && effective != wanted;
    const bool vistaDark = effective == Qt::ColorScheme::Dark && o.style == u"windowsvista";
    QString style = o.style;
    if (forced || vistaDark)
        style = QStringLiteral("fusion");
    if (QApplication::style()->name() != style)
        QApplication::setStyle(QStyleFactory::create(style));
    // A forced scheme on a desktop with the other one keeps the desktop's icon theme; use its
    // light or dark sibling ("breeze" / "breeze-dark") where one is installed.
    QString icons = o.iconTheme;
    if (forced && !icons.isEmpty()) {
        QString base = icons;
        base.remove(QRegularExpression(QStringLiteral("-dark$")));
        const QString sibling = wanted == Qt::ColorScheme::Dark ? base + QStringLiteral("-dark") : base;
        for (const QString& dir : QIcon::themeSearchPaths()) {
            if (QFileInfo::exists(dir + u'/' + sibling + QStringLiteral("/index.theme"))) {
                icons = sibling;
                break;
            }
        }
    }
    if (QIcon::themeName() != icons)
        QIcon::setThemeName(icons);
    if (forced) {
        QApplication::setPalette(wanted == Qt::ColorScheme::Dark ? darkPalette()
                                                                 : QApplication::style()->standardPalette());
        o.ownPalette = true;
    } else if (o.ownPalette) {
        QApplication::setPalette(QPalette()); // back to the platform's palette
        o.ownPalette = false;
    }
    qCDebug(lcUi) << "color scheme" << scheme << "effective" << int(hints->colorScheme()) << "style" << style
                  << (forced ? "(own palette)" : "");
}

} // namespace s3fm::theme
