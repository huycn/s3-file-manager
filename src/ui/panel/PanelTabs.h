#pragma once

#include "core/Location.h"
#include "ui/panel/PanelWidget.h" // complete for the moc-generated signal code

#include <QHash>
#include <QList>
#include <QWidget>

#include <functional>

class QSettings;
class QStackedWidget;
class QTabBar;

namespace s3fm {

// One side of the main window (task 10.5): several panels ("tabs"), one shown at a time.
// The tab bar appears once there is more than one tab. Every tab keeps its own listing,
// history, selection and search results. The owner creates (and wires) the panels through
// the factory; the last tab cannot be closed.
class PanelTabs : public QWidget
{
    Q_OBJECT

public:
    using Factory = std::function<PanelWidget*(QWidget* parent)>;

    explicit PanelTabs(Factory factory, QWidget* parent = nullptr);

    PanelWidget* current() const;
    int currentIndex() const;
    int count() const { return int(m_panels.size()); }
    PanelWidget* panel(int index) const { return m_panels.value(index); }
    const QList<PanelWidget*>& panels() const { return m_panels; }
    int indexOf(const PanelWidget* panel) const;
    QTabBar* tabBar() const { return m_tabBar; }

    // Opens a tab after the current one showing `location` (invalid: the current tab's
    // location). Column layout and hidden-file setting come from the current tab.
    PanelWidget* addTab(const Location& location = {}, bool makeCurrent = true);
    void setCurrentIndex(int index);
    void closeTab(int index);
    void closeOtherTabs(int index);
    void nextTab();
    void previousTab();

    // The folder a tab shows, or will show once opened (restored tabs load when first shown).
    Location locationOf(int index) const;
    // Tab text: the folder name (search results marked as such).
    static QString tabTitle(const Location& location, bool searchResults);

    // "tabs" array (locations), "currentTab" and the column layout ("header").
    void saveState(QSettings& settings) const;
    // Replaces the tabs by the saved ones (or a single tab at the saved "location").
    void restoreState(QSettings& settings);

Q_SIGNALS:
    // The tab shown changed (also when the shown tab was closed); `previous` may be null.
    void currentChanged(s3fm::PanelWidget* current, s3fm::PanelWidget* previous);
    // A tab was added or closed.
    void countChanged();
    // The user clicked a tab (also the current one), or used its context menu.
    void tabBarActivated();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    PanelWidget* insertTab(int index, const Location& location, const PanelWidget* settingsFrom, bool deferLoad);
    void onTabBarCurrentChanged(int index);
    void updateTitle(PanelWidget* panel);
    void updateTabBar();
    void showTabMenu(const QPoint& pos);

    Factory m_factory;
    QTabBar* m_tabBar;
    QStackedWidget* m_stack;
    QList<PanelWidget*> m_panels; // in tab order
    PanelWidget* m_current = nullptr;
    QHash<const PanelWidget*, Location> m_deferred;  // restored tabs not shown yet
    QHash<const PanelWidget*, Location> m_requested; // opened, first listing not there yet
};

} // namespace s3fm
