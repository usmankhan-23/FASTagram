#include "ui/screens/LoginScreen.h"

#include "core/Theme.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/SignUpScreen.h"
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

    // Only checks that both fields were filled in. Whether the account exists
    // and the password is right is decided by the UserManager in Stage 3.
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

    std::string username = usernameBox.getText();
    passwordBox.setText("");

    if (addAccountMode)
    {
        // Stage 2: only the sample accounts exist, so the username must be
        // one of them (for example "robotics"). It is added to the list of
        // open accounts; Stage 3 asks the UserManager and the Session instead.
        int person = SampleContent::findPersonByUsername(username);
        if (person == -1)
        {
            usernameBox.setError("No sample account has this username (try \"robotics\").");
            return;
        }
        SampleContent::addOpenAccount(person);
        manager.showToast("Account added: " + SampleContent::getPersonName(person));
        manager.goBack();
    }
    else
    {
        // TEMPORARY: a sample username (e.g. "robotics") signs in as that
        // account; any other name uses the default sample student.
        int person = SampleContent::findPersonByUsername(username);
        if (person == -1)
        {
            person = 0;
        }
        SampleContent::setCurrentUser(person);
        manager.enterMainWindow();
    }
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
    Icons::drawAppMark({ centreX, markY + 36.0f }, 72.0f, Widget::toRaylib(theme.getPrimary()));
    float y = markY + 72.0f + 12.0f;
    std::string name = "FASTagram";
    Fonts::drawText(name, centreX - Fonts::measureWidth(name, 30, true) / 2.0f, y, 30,
                    Widget::toRaylib(theme.getPrimaryDark()), true);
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
