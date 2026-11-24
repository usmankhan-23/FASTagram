#include "ui/screens/NotificationScreen.h"

NotificationScreen::NotificationScreen(ScreenManager& screenManager)
    : Screen(screenManager)
{
}

std::string NotificationScreen::getTitle() const
{
    return "Notifications";
}

void NotificationScreen::update(Rectangle area)
{
    (void)area;
}

void NotificationScreen::draw(Rectangle area) const
{
    drawEmptyState(area, Icons::BELL, "No notifications yet",
                   "Likes, comments and new followers will show up here.");
}
