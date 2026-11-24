#pragma once

#include "ui/screens/Screen.h"

// ProfileScreen is the fifth tab: the signed-in user's profile (feature R1).
// Its gear icon opens Settings. Part 2B only provides the shell and the
// gear; the profile itself is added in part 2E.
class ProfileScreen : public Screen
{
public:
    explicit ProfileScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;
};
