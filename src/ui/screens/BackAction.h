#pragma once

#include "ui/screens/ScreenAction.h"

// T3: Esc / back arrow - closes the top screen (if there is one to close).
class BackAction : public ScreenAction
{
public:
    std::string getName() const override;
    std::string getShortcut() const override;
    void run(ScreenManager& manager) override;
};
