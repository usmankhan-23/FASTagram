#pragma once

#include "ui/widgets/Button.h"
#include "ui/widgets/Widget.h"

// BottomBar is the five-tab bar at the bottom of the main window:
// Home, Explore, New post, Notifications and Profile (handbook section 2).
// It only reports which tab was clicked; the ScreenManager does the switching.
class BottomBar : public Widget
{
public:
    static const int TAB_COUNT = 5;

    BottomBar();

    // Highlights the tab that is currently shown.
    void setActiveTab(int tabIndex);

    // The tab clicked this frame (0 to 4), or -1 if none.
    int getClickedTab() const;

    void update() override;
    void draw() const override;

private:
    Button tabButtons[TAB_COUNT];
    int activeTab;
    int clickedTab;
};
