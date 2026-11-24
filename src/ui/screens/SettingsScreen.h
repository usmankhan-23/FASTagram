#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Toggle.h"

// SettingsScreen (screen 11) - opened from the gear on the Profile tab.
// Part 2B contains the Appearance section with the working light/dark
// switch (feature T1). The window and account sections are added in part 2E.
class SettingsScreen : public Screen
{
public:
    explicit SettingsScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    Toggle darkThemeToggle;
    Rectangle appearanceCard;
};
