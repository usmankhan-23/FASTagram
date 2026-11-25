#include "ui/screens/FullScreenAction.h"

#include "raylib.h"

std::string FullScreenAction::getName() const
{
    return "Full screen";
}

std::string FullScreenAction::getShortcut() const
{
    return "F11";
}

void FullScreenAction::run(ScreenManager& manager)
{
    (void)manager;
    ToggleBorderlessWindowed();
}
