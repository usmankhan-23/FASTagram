#include "ui/screens/NewPostAction.h"

#include "ui/screens/ScreenManager.h"

std::string NewPostAction::getName() const
{
    return "New post";
}

std::string NewPostAction::getShortcut() const
{
    return "Ctrl+N";
}

void NewPostAction::run(ScreenManager& manager)
{
    if (manager.isInMainWindow())
    {
        manager.switchTab(ScreenManager::NEW_POST_TAB);
    }
}
