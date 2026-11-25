#include "ui/screens/BackAction.h"

#include "ui/screens/ScreenManager.h"

std::string BackAction::getName() const
{
    return "Back";
}

std::string BackAction::getShortcut() const
{
    return "Esc";
}

void BackAction::run(ScreenManager& manager)
{
    if (manager.canGoBack())
    {
        manager.goBack();
    }
}
