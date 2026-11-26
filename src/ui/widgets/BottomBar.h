#pragma once

#include "ui/widgets/Button.h"
#include "ui/widgets/Widget.h"

// BottomBar is the five-tab bar at the bottom of the main window:
// Home, Explore, New post, Notifications and Profile (handbook section 2).
// It only reports which tab was clicked; the ScreenManager does the switching.
//
// F6: the bell shows the number of unread notifications. The bar does not
// count them itself: the ScreenManager hears about changes (it is a
// NotificationObserver) and passes the new number with setUnreadCount().
class BottomBar : public Widget
{
public:
    static const int TAB_COUNT = 5;
    static const int BELL_TAB = 3;            // the Notifications tab

    BottomBar();

    // Highlights the tab that is currently shown.
    void setActiveTab(int tabIndex);

    // F6: the number shown on the bell (0 = no badge).
    void setUnreadCount(int count);

    // The tab clicked this frame (0 to 4), or -1 if none.
    int getClickedTab() const;

    void update() override;
    void draw() const override;

private:
    Button tabButtons[TAB_COUNT];
    int activeTab;
    int clickedTab;
    int unreadCount;
};
