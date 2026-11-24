#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/TextBox.h"

// LoginScreen (screen 01): username, password, "Log in", and a button that
// opens the sign-up form (feature A2).
//
// It is used in two ways:
//   - normal mode: the first screen of the program, without a top bar;
//   - "add account" mode (feature A7): opened from Switch account in the
//     main window, with a back arrow. Logging in there adds the account to
//     the list of open accounts instead of replacing the current one.
//
// TEMPORARY (Stage 2): there are no stored accounts yet, so any non-empty
// username and password are accepted. In Stage 3 the UserManager checks
// the password hash and the Session remembers who is signed in.
class LoginScreen : public Screen
{
public:
    LoginScreen(ScreenManager& screenManager, bool addAccount);

    std::string getTitle() const override;
    bool showsTopBar() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void layout(Rectangle area);
    void tryLogIn();

    bool addAccountMode;
    TextBox usernameBox;
    TextBox passwordBox;
    Button logInButton;
    Button createAccountButton;

    // Positions worked out in layout() and used by draw().
    float formX;
    float formWidth;
    float markY;
    float orY;
};
