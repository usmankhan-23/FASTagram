#include "ui/screens/NewPostScreen.h"

NewPostScreen::NewPostScreen(ScreenManager& screenManager)
    : Screen(screenManager)
{
}

std::string NewPostScreen::getTitle() const
{
    return "New post";
}

void NewPostScreen::update(Rectangle area)
{
    (void)area;
}

void NewPostScreen::draw(Rectangle area) const
{
    drawEmptyState(area, Icons::PLUS, "Create a post",
                   "Share a photo, a short message or a poll with campus.");
}
