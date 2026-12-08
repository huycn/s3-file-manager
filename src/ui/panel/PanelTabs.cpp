#include "ui/panel/PanelTabs.h"

#include "ui/panel/PanelWidget.h"

#include <QContextMenuEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QSettings>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTabBar>
#include <QVBoxLayout>

namespace s3fm {

PanelTabs::PanelTabs(Factory factory, QWidget* parent) : QWidget(parent), m_factory(std::move(factory))
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    m_tabBar = new QTabBar(this);
    m_tabBar->setObjectName(QStringLiteral("panelTabBar"));
    m_tabBar->setDocumentMode(true);
    m_tabBar->setMovable(true);
    m_tabBar->setTabsClosable(true);
    m_tabBar->setExpanding(false);
    m_tabBar->setElideMode(Qt::ElideMiddle);
    m_tabBar->setUsesScrollButtons(true);
    m_tabBar->setFocusPolicy(Qt::NoFocus);
    m_tabBar->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tabBar->installEventFilter(this);
    m_tabBar->hide();
    layout->addWidget(m_tabBar);
    m_stack = new QStackedWidget(this);
    layout->addWidget(m_stack, 1);

    connect(m_tabBar, &QTabBar::currentChanged, this, &PanelTabs::onTabBarCurrentChanged);
    connect(m_tabBar, &QTabBar::tabMoved, this, [this](int from, int to) { m_panels.move(from, to); });
    connect(m_tabBar, &QTabBar::tabCloseRequested, this, &PanelTabs::closeTab);
    connect(m_tabBar, &QWidget::customContextMenuRequested, this, &PanelTabs::showTabMenu);
}

PanelWidget* PanelTabs::current() const
{
    return m_current;
}

int PanelTabs::currentIndex() const
{
    return int(m_panels.indexOf(m_current));
}

int PanelTabs::indexOf(const PanelWidget* panel) const
{
    for (qsizetype i = 0; i < m_panels.size(); ++i) {
        if (m_panels[i] == panel)
            return int(i);
    }
    return -1;
}

PanelWidget* PanelTabs::addTab(const Location& location, bool makeCurrent)
{
    PanelWidget* from = m_current;
    const Location where = location.isValid() || !from ? location : from->location();
    const int index = from ? currentIndex() + 1 : count();
    PanelWidget* panel = insertTab(index, where, from, false);
    if (makeCurrent || !m_current)
        setCurrentIndex(index);
    return panel;
}

PanelWidget* PanelTabs::insertTab(int index, const Location& location, const PanelWidget* settingsFrom,
                                  bool deferLoad)
{
    PanelWidget* panel = m_factory(m_stack);
    if (settingsFrom)
        panel->copyViewSettings(*settingsFrom);
    m_panels.insert(index, panel);
    m_stack->addWidget(panel);
    {
        // The first tab would become current here; switching is done by setCurrentIndex().
        const QSignalBlocker block(m_tabBar);
        m_tabBar->insertTab(index, QString());
    }
    connect(panel, &PanelWidget::locationChanged, this, [this, panel] {
        m_requested.remove(panel);
        updateTitle(panel);
    });
    if (deferLoad && location.isValid()) {
        m_deferred.insert(panel, location);
    } else if (location.isValid()) {
        m_requested.insert(panel, location); // until the listing arrives
        panel->setLocation(location);
    }
    updateTitle(panel);
    updateTabBar();
    return panel;
}

void PanelTabs::setCurrentIndex(int index)
{
    if (index < 0 || index >= count())
        return;
    {
        const QSignalBlocker block(m_tabBar);
        m_tabBar->setCurrentIndex(index);
    }
    onTabBarCurrentChanged(index);
}

void PanelTabs::onTabBarCurrentChanged(int index)
{
    PanelWidget* next = m_panels.value(index);
    if (!next || next == m_current)
        return;
    PanelWidget* previous = m_current;
    m_current = next;
    m_stack->setCurrentWidget(next);
    // A restored tab lists its folder when it is first shown.
    if (const Location deferred = m_deferred.take(next); deferred.isValid() && !next->location().isValid()) {
        m_requested.insert(next, deferred);
        next->setLocation(deferred);
    }
    Q_EMIT currentChanged(next, previous);
}

void PanelTabs::closeTab(int index)
{
    if (count() <= 1 || index < 0 || index >= count())
        return;
    PanelWidget* panel = m_panels[index];
    if (panel == m_current)
        setCurrentIndex(index + 1 < count() ? index + 1 : index - 1);
    {
        const QSignalBlocker block(m_tabBar);
        m_tabBar->removeTab(indexOf(panel));
    }
    m_panels.removeOne(panel);
    m_deferred.remove(panel);
    m_requested.remove(panel);
    m_stack->removeWidget(panel);
    panel->hide();
    panel->deleteLater(); // not now: the close may come from one of its own signals
    updateTabBar();
}

void PanelTabs::closeOtherTabs(int index)
{
    PanelWidget* keep = m_panels.value(index);
    if (!keep)
        return;
    setCurrentIndex(index);
    for (int i = count() - 1; i >= 0; --i) {
        if (m_panels[i] != keep)
            closeTab(i);
    }
}

void PanelTabs::nextTab()
{
    if (count() > 1)
        setCurrentIndex((currentIndex() + 1) % count());
}

void PanelTabs::previousTab()
{
    if (count() > 1)
        setCurrentIndex((currentIndex() + count() - 1) % count());
}

Location PanelTabs::locationOf(int index) const
{
    const PanelWidget* panel = m_panels.value(index);
    if (!panel)
        return {};
    if (const Location shown = panel->location(); shown.isValid())
        return shown;
    if (const Location requested = m_requested.value(panel); requested.isValid())
        return requested;
    return m_deferred.value(panel);
}

QString PanelTabs::tabTitle(const Location& l, bool searchResults)
{
    QString name;
    if (l.isS3Root())
        name = QStringLiteral("s3://");
    else if (l.isValid())
        name = l.name().isEmpty() ? l.displayString() : l.name();
#ifdef Q_OS_WIN
    if (l.isLocal() && name.isEmpty())
        name = tr("Computer");
#endif
    if (searchResults)
        return tr("%1 (search)", "tab title of search results; %1 is the folder searched").arg(name);
    return name;
}

void PanelTabs::updateTitle(PanelWidget* panel)
{
    const int index = indexOf(panel);
    if (index < 0)
        return;
    const Location location = locationOf(index);
    QString title = tabTitle(location, panel->isSearchResults());
    m_tabBar->setTabText(index, title.replace(u'&', QStringLiteral("&&")));
    m_tabBar->setTabToolTip(index, location.displayString());
}

void PanelTabs::updateTabBar()
{
    m_tabBar->setVisible(count() > 1);
    Q_EMIT countChanged();
}

void PanelTabs::showTabMenu(const QPoint& pos)
{
    const int index = m_tabBar->tabAt(pos);
    Q_EMIT tabBarActivated();
    QMenu menu(this);
    menu.addAction(tr("New Tab"), this, [this, index] {
        if (index >= 0)
            setCurrentIndex(index);
        addTab();
    });
    if (index >= 0) {
        QAction* close = menu.addAction(tr("Close Tab"), this, [this, index] { closeTab(index); });
        close->setEnabled(count() > 1);
        QAction* others =
            menu.addAction(tr("Close Other Tabs"), this, [this, index] { closeOtherTabs(index); });
        others->setEnabled(count() > 1);
    }
    menu.exec(m_tabBar->mapToGlobal(pos));
}

bool PanelTabs::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_tabBar) {
        switch (event->type()) {
        case QEvent::MouseButtonPress: {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() == Qt::LeftButton)
                Q_EMIT tabBarActivated();
            break;
        }
        case QEvent::MouseButtonRelease: {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() == Qt::MiddleButton) {
                const int index = m_tabBar->tabAt(mouse->position().toPoint());
                if (index >= 0) {
                    closeTab(index);
                    return true;
                }
            }
            break;
        }
        case QEvent::MouseButtonDblClick: {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() == Qt::LeftButton && m_tabBar->tabAt(mouse->position().toPoint()) < 0) {
                addTab();
                return true;
            }
            break;
        }
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void PanelTabs::saveState(QSettings& settings) const
{
    if (m_current) {
        m_current->saveState(settings); // "location" (of the shown tab) and "header"
        settings.setValue(QStringLiteral("location"), locationOf(currentIndex()).toString()); // may be loading
    }
    settings.remove(QStringLiteral("tabs"));
    settings.beginWriteArray(QStringLiteral("tabs"), count());
    for (int i = 0; i < count(); ++i) {
        settings.setArrayIndex(i);
        settings.setValue(QStringLiteral("location"), locationOf(i).toString());
    }
    settings.endArray();
    settings.setValue(QStringLiteral("currentTab"), currentIndex());
}

void PanelTabs::restoreState(QSettings& settings)
{
    while (count() > 1)
        closeTab(count() - 1);
    QList<Location> saved;
    const int n = settings.beginReadArray(QStringLiteral("tabs"));
    for (int i = 0; i < n; ++i) {
        settings.setArrayIndex(i);
        saved.push_back(Location::fromString(settings.value(QStringLiteral("location")).toString()));
    }
    settings.endArray();
    const int shown = settings.value(QStringLiteral("currentTab"), 0).toInt();
    PanelWidget* first = m_current;
    if (!first)
        return;
    first->restoreState(settings); // the shown tab: "location" and "header"
    if (saved.size() < 2 || shown < 0 || shown >= saved.size())
        return;
    int position = 0;
    for (int i = 0; i < saved.size(); ++i) {
        if (i == shown) {
            ++position;
            continue;
        }
        if (!saved[i].isValid())
            continue; // e.g. written by a newer version
        insertTab(position++, saved[i], first, true);
    }
    setCurrentIndex(indexOf(first));
}

} // namespace s3fm
