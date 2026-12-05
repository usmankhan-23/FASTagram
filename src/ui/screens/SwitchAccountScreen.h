#pragma once

#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"

// SwitchAccountScreen - move between signed-in accounts without typing a
// password again (feature A7). Opened from Settings or from the Profile tab.
// It lists the accounts that are open in this session (the current one has
// a tick); choosing another switches with one call. "Add account" opens the
// Login screen in "add account" mode.
//
// The Session object owns the list of open accounts, and switching is one
// call on the Session; the tabs are then rebuilt for the new account.
class SwitchAccountScreen : public Screen
{
public:
    explicit SwitchAccountScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    DynamicArray<Button> rows;
    Button addAccountButton;
    float listTitleY;
};
