#pragma once

#include "ui/screens/ScreenAction.h"

// T3: F11 - full screen on/off. "Borderless windowed" fills the monitor
// without changing the screen resolution, which is safer than true full screen.
class FullScreenAction : public ScreenAction
{
public:
    std::string getName() const override;
    std::string getShortcut() const override;
    void run(ScreenManager& manager) override;
};
