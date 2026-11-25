#pragma once

#include "ui/screens/ScreenAction.h"

// T3: F1 - shows/hides the outline of every widget (the layout overlay).
class LayoutOverlayAction : public ScreenAction
{
public:
    std::string getName() const override;
    std::string getShortcut() const override;
    void run(ScreenManager& manager) override;
};
