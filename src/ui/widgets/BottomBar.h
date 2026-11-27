#pragma once

#include "ui/widgets/AnimatedValue.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Widget.h"

// BottomBar is the five-tab bar at the bottom of the main window:
// Home, Explore, New post, Notifications and Profile (handbook section 2).
// It only reports which tab was clicked; the ScreenManager does the switching.
//
// F6: the bell shows the number of unread notifications. The bar does not
// count them itself: the ScreenManager hears about changes (it is a
// NotificationObserver) and passes the new number with setUnreadCount().
//
// LOOK AND MOTION: thin outline icons; the active tab's icon fades into its
// filled version, a short line slides under the active tab, a pressed icon
// shrinks a little, and the badge bounces when the unread count goes up.
// The five Buttons still do all the clicking; the bar only draws the icons
// itself so it can animate them.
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
    Icons::Type tabIcons[TAB_COUNT];
    int activeTab;
    int clickedTab;
    int unreadCount;

    // Motion
    AnimatedValue activeAmount[TAB_COUNT];   // 0 = outline icon, 1 = filled (active) icon
    AnimatedValue iconScale[TAB_COUNT];      // shrinks to 0.88 while a tab is pressed
    AnimatedValue indicatorX;                // centre of the sliding line under the active tab
    AnimatedValue badgeScale;                // 1 normally; bounces when the count goes up
    bool indicatorPlaced;                    // false until the first update (then it slides)
};
