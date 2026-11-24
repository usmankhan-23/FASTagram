#include "ui/screens/ProfileScreen.h"

#include "ui/screens/ScreenManager.h"
#include "ui/screens/SettingsScreen.h"
#include "ui/widgets/TopBar.h"

ProfileScreen::ProfileScreen(ScreenManager& screenManager)
    : Screen(screenManager)
{
}

std::string ProfileScreen::getTitle() const
{
    return "Profile";
}

void ProfileScreen::addTopBarActions(TopBar& bar) const
{
    bar.setIconAction(0, Icons::GEAR, "Settings");
}

void ProfileScreen::onTopBarAction(int slot)
{
    if (slot == 0)
    {
        // Settings is a detail screen: created with "new" and handed to the
        // ScreenManager, which owns it from now on and deletes it on "back".
        manager.push(new SettingsScreen(manager));
    }
}

void ProfileScreen::update(Rectangle area)
{
    (void)area;
}

void ProfileScreen::draw(Rectangle area) const
{
    drawEmptyState(area, Icons::USER, "Your profile",
                   "Your posts, followers and badges will appear here.");
}
