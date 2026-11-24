#include "ui/screens/HomeScreen.h"

HomeScreen::HomeScreen(ScreenManager& screenManager)
    : Screen(screenManager)
{
}

std::string HomeScreen::getTitle() const
{
    return "Home";
}

// Home shows the FASTagram logo in the top bar instead of a title.
bool HomeScreen::showsLogo() const
{
    return true;
}

void HomeScreen::update(Rectangle area)
{
    (void)area;
}

void HomeScreen::draw(Rectangle area) const
{
    drawEmptyState(area, Icons::HOME, "Your feed is empty",
                   "Posts from the people you follow will appear here.");
}
