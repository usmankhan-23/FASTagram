#include "ui/screens/LoginScreen.h"

#include "core/Theme.h"
#include "core/ValidationException.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/SignUpScreen.h"
#include "ui/widgets/AppMark.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float FIELD_HEIGHT = 46.0f;
static const float ERROR_SPACE = 18.0f;     // room for a red error line under a field
static const float MAX_FORM_WIDTH = 360.0f;

LoginScreen::LoginScreen(ScreenManager& screenManager, bool addAccount)
    : Screen(screenManager),
      addAccountMode(addAccount),
      usernameBox("Username"),
      passwordBox("Password"),
      logInButton("Log in", Button::PRIMARY),
      createAccountButton("Create an account", Button::SECONDARY),
      formX(0.0f), formWidth(0.0f), markY(0.0f), orY(0.0f)
{
    usernameBox.setMaxLength(30);
    passwordBox.setMaxLength(64);
    passwordBox.setPasswordMode(true);

    // Adding a second account only needs an existing account.
    createAccountButton.setVisible(!addAccountMode);
}

std::string LoginScreen::getTitle() const
{
    if (addAccountMode)
    {
        return "Add account";
    }
    return "Log in";
}

// The first screen has no top bar; the "add account" version has one
// (with a back arrow) because it is opened from inside the main window.
bool LoginScreen::showsTopBar() const
{
    return addAccountMode;
}

// Coming back to this screen (after sign-up or after logging out):
// the password and any old error messages are cleared.
void LoginScreen::onShow()
{
    passwordBox.setText("");
    usernameBox.setError("");
    passwordBox.setError("");
}

void LoginScreen::layout(Rectangle area)
{
    formWidth = area.width - 48.0f;
    if (formWidth > MAX_FORM_WIDTH)
    {
        formWidth = MAX_FORM_WIDTH;
    }
    formX = area.x + (area.width - formWidth) / 2.0f;

    // Total height of everything below, used to centre the form vertically.
    float blockHeight = 72.0f + 12.0f + 30.0f + 6.0f + 18.0f + 32.0f
                        + (FIELD_HEIGHT + ERROR_SPACE) * 2.0f + 12.0f
                        + Theme::BUTTON_HEIGHT + 18.0f + 16.0f + 18.0f + Theme::BUTTON_HEIGHT;
    float top = area.y + (area.height - blockHeight) / 2.0f;
    if (top < area.y + Theme::SPACE_XL)
    {
        top = area.y + Theme::SPACE_XL;
    }

    markY = top;
    float y = top + 72.0f + 12.0f + 30.0f + 6.0f + 18.0f + 32.0f;   // below mark, name and tagline

    usernameBox.setBounds({ formX, y, formWidth, FIELD_HEIGHT });
    y += FIELD_HEIGHT + ERROR_SPACE;
    passwordBox.setBounds({ formX, y, formWidth, FIELD_HEIGHT });
    y += FIELD_HEIGHT + ERROR_SPACE + 12.0f;

    logInButton.setBounds({ formX, y, formWidth, static_cast<float>(Theme::BUTTON_HEIGHT) });
    y += Theme::BUTTON_HEIGHT + 18.0f;
    orY = y;
    y += 16.0f + 18.0f;
    createAccountButton.setBounds({ formX, y, formWidth, static_cast<float>(Theme::BUTTON_HEIGHT) });
}

void LoginScreen::tryLogIn()
{
    usernameBox.setError("");
    passwordBox.setError("");

    // First the simple check that both fields were filled in.
    bool missing = false;
    if (usernameBox.getText().empty())
    {
        usernameBox.setError("Please enter your username.");
        missing = true;
    }
    if (passwordBox.getText().empty())
    {
        passwordBox.setError("Please enter your password.");
        missing = true;
    }
    if (missing)
    {
        return;
    }

    AppServices& app = services();
    std::string username = usernameBox.getText();
    std::string password = passwordBox.getText();
    passwordBox.setText("");

    int accountId = -1;
    try
    {
        // A2: the UserManager compares the password with the stored hash.
        accountId = app.users.logIn(username, password);
    }
    catch (const ValidationException& problem)
    {
        passwordBox.setError(problem.what());
        return;
    }

    if (addAccountMode && app.session.isOpen(accountId))
    {
        usernameBox.setError("This account is already open.");
        return;
    }

    // The Session remembers who is signed in (A2). In "add account" mode the
    // account joins the open accounts and becomes the current one (A7).
    app.session.logIn(accountId);
    app.chats.markDeliveredFor(accountId);   // M3: waiting messages are delivered
    usernameBox.setText("");
    if (addAccountMode)
    {
        manager.showToast("Account added: " + app.users.getDisplayName(accountId));
    }
    manager.enterMainWindow();   // fresh tabs for the signed-in account
}

void LoginScreen::update(Rectangle area)
{
    layout(area);

    usernameBox.update();
    passwordBox.update();
    logInButton.update();
    createAccountButton.update();

    // Enter in the username box moves on to the password box;
    // Enter in the password box logs in.
    if (usernameBox.wasSubmitted())
    {
        usernameBox.setFocused(false);
        passwordBox.setFocused(true);
    }
    if (logInButton.wasClicked() || passwordBox.wasSubmitted())
    {
        tryLogIn();
    }
    if (createAccountButton.wasClicked())
    {
        manager.push(new SignUpScreen(manager));
    }
}

void LoginScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    float centreX = area.x + area.width / 2.0f;

    // App mark, name and tagline.
    AppMark::draw({ centreX, markY + 36.0f }, 72.0f);
    float y = markY + 72.0f + 12.0f;
    std::string name = "FASTagram";
    // The wordmark uses Inter Bold, the same font as screen titles.
    Fonts::drawTitle(name, centreX - Fonts::measureTitleWidth(name, 30) / 2.0f, y, 30,
                     Widget::toRaylib(theme.getTextMain()));
    y += 30.0f + 6.0f;

    std::string tagline = "Campus life, shared.";
    if (addAccountMode)
    {
        tagline = "Log in to another account.";
    }
    Fonts::drawText(tagline, centreX - Fonts::measureWidth(tagline, Theme::FONT_BODY) / 2.0f, y,
                    Theme::FONT_BODY, Widget::toRaylib(theme.getTextMuted()));

    usernameBox.draw();
    passwordBox.draw();
    logInButton.draw();

    if (!addAccountMode)
    {
        // "---- or ----"
        Color lineColour = Widget::toRaylib(theme.getBorder());
        float orWidth = Fonts::measureWidth("or", Theme::FONT_CAPTION + 1);
        float lineY = orY + 8.0f;
        DrawLineEx({ formX, lineY }, { centreX - orWidth / 2.0f - 10.0f, lineY }, 1.0f, lineColour);
        DrawLineEx({ centreX + orWidth / 2.0f + 10.0f, lineY }, { formX + formWidth, lineY }, 1.0f, lineColour);
        Fonts::drawText("or", centreX - orWidth / 2.0f, orY, Theme::FONT_CAPTION + 1,
                        Widget::toRaylib(theme.getTextMuted()));
        createAccountButton.draw();
    }
}
