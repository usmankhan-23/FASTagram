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
// The UserManager checks the username and the password hash (A2); the one
// Session object then remembers who is signed in for the whole run.
//
// INTRO (drawing only, once per program run): the app mark "draws itself"
// (AppMark::drawReveal, about 0.9 s), then the name and tagline fade in.
// The form works from the first frame. The "add account" version skips it.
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

    float introSeconds;   // time since the screen was made (drives the intro)
};
