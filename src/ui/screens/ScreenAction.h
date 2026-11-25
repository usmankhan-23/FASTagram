#pragma once

#include <string>

class ScreenManager;

// ScreenAction is one thing the user can ask the program to do, such as
// "go back" or "full screen" (feature T3).
//
// Each action is a small OBJECT. The keyboard shortcut (e.g. F11) and the
// menu item (e.g. the "Full screen" switch in Settings) both call the SAME
// object's run() - one action, two triggers - so the two can never behave
// differently.
//
// ABSTRACT BASE CLASS; the actions are BackAction, NewPostAction,
// FullScreenAction and LayoutOverlayAction. The ScreenManager owns them.
class ScreenAction
{
public:
    virtual ~ScreenAction() = default;

    virtual std::string getName() const = 0;       // e.g. "Full screen"
    virtual std::string getShortcut() const = 0;   // e.g. "F11"
    virtual void run(ScreenManager& manager) = 0;
};
