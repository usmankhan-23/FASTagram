#pragma once

#include "ui/screens/ScreenAction.h"

// T3: Ctrl+N - opens the New post tab (only when signed in).
class NewPostAction : public ScreenAction
{
public:
    std::string getName() const override;
    std::string getShortcut() const override;
    void run(ScreenManager& manager) override;
};
