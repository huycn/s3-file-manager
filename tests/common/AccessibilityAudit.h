#pragma once

// Accessibility checks for a window and everything in it (task 11.4).

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QAccessible>
#include <QApplication>
#include <QButtonGroup>
#include <QComboBox>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QSet>
#include <QStringList>
#include <QTabBar>
#include <QTabWidget>
#include <QTest>
#include <QWidget>

#include <algorithm>

namespace s3fm::test {

// "QLineEdit 'filter' in PanelWidget > MainWindow": enough to find a widget in the source.
inline QString describe(const QWidget* w)
{
    QString text = QString::fromLatin1(w->metaObject()->className());
    if (!w->objectName().isEmpty())
        text += QStringLiteral(" '%1'").arg(w->objectName());
    if (const auto* b = qobject_cast<const QAbstractButton*>(w); b && !b->text().isEmpty())
        text += QStringLiteral(" \"%1\"").arg(b->text());
    QStringList chain;
    for (const QWidget* p = w->parentWidget(); p && chain.size() < 3; p = p->parentWidget()) {
        if (!p->objectName().isEmpty() || p->isWindow())
            chain << QString::fromLatin1(p->metaObject()->className()) +
                         (p->objectName().isEmpty() ? QString() : u'\'' + p->objectName() + u'\'');
    }
    if (!chain.isEmpty())
        text += QStringLiteral(" in ") + chain.join(QStringLiteral(" > "));
    return text;
}

// Widgets that the audit looks at: shown, enabled and able to take keyboard focus. Parts of
// a composite control are skipped, as the control stands for them: the editor inside a
// spin box, combo box or key sequence edit. Tab bars are announced through their tabs.
inline QList<QWidget*> focusableWidgets(QWidget* root)
{
    QList<QWidget*> out;
    const auto all = root->findChildren<QWidget*>();
    for (QWidget* w : all) {
        if (!w->isVisibleTo(root) || !w->isEnabled() || !(w->focusPolicy() & Qt::TabFocus))
            continue;
        if (w->window() != root->window())
            continue; // a separate window (dialog, popup) owned by root
        if (qobject_cast<QTabBar*>(w) || qobject_cast<QTabWidget*>(w))
            continue;
        bool part = false;
        for (QWidget* p = w->parentWidget(); p && p != root && !part; p = p->parentWidget())
            part = qobject_cast<QComboBox*>(p) || qobject_cast<QAbstractSpinBox*>(p) ||
                   qobject_cast<QKeySequenceEdit*>(p);
        if (!part)
            out << w;
    }
    return out;
}

// Focusable widgets that a screen reader would announce without a name.
inline QStringList unnamedWidgets(QWidget* root)
{
    QStringList out;
    const auto labels = root->window()->findChildren<QLabel*>();
    auto hasBuddy = [&labels](QWidget* w) {
        return std::any_of(labels.begin(), labels.end(), [w](QLabel* l) { return l->buddy() == w; });
    };
    for (QWidget* w : focusableWidgets(root)) {
        QAccessibleInterface* iface = QAccessible::queryAccessibleInterface(w);
        // Some platforms name a combo box after its current text, others do not: that text is
        // its value, so a combo box needs a label or a name of its own.
        if (qobject_cast<QComboBox*>(w) && w->accessibleName().isEmpty() && !hasBuddy(w))
            out << describe(w);
        else if (!iface || iface->text(QAccessible::Name).trimmed().isEmpty())
            out << describe(w);
    }
    return out;
}

// Shown labels with a mnemonic (&x) but no buddy: Alt+x does nothing.
inline QStringList labelsWithoutBuddy(QWidget* root)
{
    QStringList out;
    const auto labels = root->findChildren<QLabel*>();
    for (QLabel* l : labels) {
        if (!l->isVisibleTo(root) || l->window() != root->window() || l->buddy())
            continue;
        if (l->textFormat() == Qt::RichText ||
            (l->textFormat() == Qt::AutoText && Qt::mightBeRichText(l->text())))
            continue;
        const QString text = QString(l->text()).replace(QStringLiteral("&&"), QString());
        if (text.contains(u'&'))
            out << QStringLiteral("QLabel \"%1\" in %2").arg(l->text(), describe(l->parentWidget()));
    }
    return out;
}

// Focusable widgets that Tab (from the first one, all the way round) never reaches.
inline QStringList unreachableByTab(QWidget* root)
{
    QWidget* window = root->window();
    window->activateWindow();
    const QList<QWidget*> focusable = focusableWidgets(root);
    if (focusable.isEmpty())
        return {};
    QSet<QWidget*> reached;
    focusable.first()->setFocus(Qt::TabFocusReason);
    for (int i = 0; i < 4 * focusable.size() + 10; ++i) {
        if (QWidget* f = QApplication::focusWidget())
            reached.insert(f);
        QTest::keyClick(QApplication::focusWidget() ? QApplication::focusWidget() : window, Qt::Key_Tab);
    }
    // Tab stops once in a group of exclusive radio buttons; the arrow keys move inside it.
    auto groupReached = [&reached](QWidget* w) {
        auto* radio = qobject_cast<QRadioButton*>(w);
        if (!radio)
            return false;
        QList<QAbstractButton*> group;
        if (radio->group() && radio->group()->exclusive())
            group = radio->group()->buttons();
        else if (radio->autoExclusive() && radio->parentWidget())
            group = radio->parentWidget()->findChildren<QAbstractButton*>(Qt::FindDirectChildrenOnly);
        return std::any_of(group.begin(), group.end(), [&reached](QAbstractButton* b) {
            return qobject_cast<QRadioButton*>(b) && reached.contains(b);
        });
    };
    QStringList out;
    for (QWidget* w : focusable) {
        // Views take focus as a whole; a widget that forwards focus counts through its proxy.
        if (!reached.contains(w) && !(w->focusProxy() && reached.contains(w->focusProxy())) &&
            !groupReached(w))
            out << describe(w);
    }
    return out;
}

} // namespace s3fm::test
