#include "ui/screens/ExploreScreen.h"

ExploreScreen::ExploreScreen(ScreenManager& screenManager)
    : Screen(screenManager)
{
}

std::string ExploreScreen::getTitle() const
{
    return "Explore";
}

void ExploreScreen::update(Rectangle area)
{
    (void)area;
}

void ExploreScreen::draw(Rectangle area) const
{
    drawEmptyState(area, Icons::SEARCH, "Nothing to explore yet",
                   "Public posts from around campus will appear here.");
}
