#include "ui/screens/SignUpScreen.h"

#include "core/RollNumber.h"
#include "core/Theme.h"
#include "core/ValidationException.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float FIELD_HEIGHT = 46.0f;
static const float FIELD_GAP = 30.0f;        // includes room for a red error line
static const float MAX_FORM_WIDTH = 400.0f;

SignUpScreen::SignUpScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      selectedType(0),
      usernameBox("Username"),
      displayNameBox("Display name"),
      passwordBox("Password"),
      rollNumberBox("Roll number"),
      createButton("Create account", Button::PRIMARY),
      logInLink("Already have an account? Log in", Button::TEXT),
      contentX(0.0f), headingY(0.0f), typeTitleY(0.0f), detailsTitleY(0.0f), rollHintY(0.0f)
{
    const char* typeNames[TYPE_COUNT] = { "Student", "Faculty", "Society" };
    for (int i = 0; i < TYPE_COUNT; i++)
    {
        typeChips[i] = Button(typeNames[i], Button::CHIP);
    }
    selectType(0);

    usernameBox.setMaxLength(Account::MAX_USERNAME_LENGTH);
    displayNameBox.setMaxLength(Account::MAX_DISPLAY_NAME_LENGTH);
    passwordBox.setMaxLength(64);
    passwordBox.setPasswordMode(true);
    rollNumberBox.setMaxLength(12);
}

std::string SignUpScreen::getTitle() const
{
    return "Create account";
}

void SignUpScreen::selectType(int index)
{
    selectedType = index;
    for (int i = 0; i < TYPE_COUNT; i++)
    {
        typeChips[i].setSelected(i == index);
    }
}

bool SignUpScreen::isStudentSelected() const
{
    return selectedType == 0;
}

void SignUpScreen::layout(Rectangle area)
{
    float width = area.width - Theme::SPACE_L * 2.0f;
    if (width > MAX_FORM_WIDTH)
    {
        width = MAX_FORM_WIDTH;
    }
    contentX = area.x + (area.width - width) / 2.0f;
    float x = contentX;
    float y = scroll.getContentTop() + Theme::SPACE_XL;

    headingY = y;
    y += Theme::FONT_HEADING + 8.0f + Theme::FONT_BODY + Theme::SPACE_XL;

    // Account type chips, side by side.
    typeTitleY = y;
    y += 24.0f;
    float chipX = x;
    for (int i = 0; i < TYPE_COUNT; i++)
    {
        float chipWidth = Fonts::measureWidth(typeChips[i].getText(), Theme::FONT_CAPTION + 1) + 36.0f;
        typeChips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_XL;

    detailsTitleY = y;
    y += 24.0f;
    usernameBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    displayNameBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    passwordBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;

    // The roll number field only exists for Student accounts.
    rollNumberBox.setVisible(isStudentSelected());
    if (isStudentSelected())
    {
        rollNumberBox.setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + 4.0f;
        rollHintY = y;
        y += FIELD_GAP;
    }

    y += Theme::SPACE_S;
    createButton.setBounds({ x, y, width, static_cast<float>(Theme::BUTTON_HEIGHT) });
    y += Theme::BUTTON_HEIGHT + Theme::SPACE_M;
    logInLink.setBounds({ x, y, width, static_cast<float>(Theme::BUTTON_HEIGHT) });
    y += Theme::BUTTON_HEIGHT + Theme::SPACE_XL;

    scroll.setContentHeight(y - scroll.getContentTop());
}

void SignUpScreen::tryCreateAccount()
{
    usernameBox.setError("");
    displayNameBox.setError("");
    passwordBox.setError("");
    rollNumberBox.setError("");

    // Each rule is asked from the class that owns it, so every mistake can be
    // shown under its own box at the same time (A1, X1).
    bool problem = false;
    try
    {
        Account::cleanUsername(usernameBox.getText());
    }
    catch (const ValidationException& error)
    {
        usernameBox.setError(error.what());
        problem = true;
    }
    try
    {
        Account::checkDisplayName(displayNameBox.getText());
    }
    catch (const ValidationException& error)
    {
        displayNameBox.setError(error.what());
        problem = true;
    }
    try
    {
        Account::checkPasswordRule(passwordBox.getText());
    }
    catch (const ValidationException& error)
    {
        passwordBox.setError(error.what());
        problem = true;
    }
    if (isStudentSelected())
    {
        if (rollNumberBox.getText().empty())
        {
            rollNumberBox.setError("Students need a roll number.");
            problem = true;
        }
        else if (!RollNumber::isValid(rollNumberBox.getText()))
        {
            rollNumberBox.setError("Use the campus format, for example i26-1234.");
            problem = true;
        }
    }
    if (problem)
    {
        return;
    }

    // The account kinds offered by the form, in chip order (A3).
    std::uint8_t tags[TYPE_COUNT] = { Account::TAG_STUDENT, Account::TAG_FACULTY, Account::TAG_SOCIETY };
    try
    {
        // The UserManager creates the account (through the AccountFactory)
        // and refuses a username or roll number that is already taken.
        services().users.signUp(tags[selectedType], usernameBox.getText(), displayNameBox.getText(),
                                passwordBox.getText(), rollNumberBox.getText());
    }
    catch (const ValidationException& error)
    {
        std::string message = error.what();
        if (message.find("roll number") != std::string::npos)
        {
            rollNumberBox.setError(message);
        }
        else
        {
            usernameBox.setError(message);
        }
        return;
    }

    // Back to the Login screen, which now accepts the new account.
    manager.showToast("Account created. You can log in now.");
    manager.goBack();
}

void SignUpScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    layout(area);

    scroll.beginInput();
    for (int i = 0; i < TYPE_COUNT; i++)
    {
        typeChips[i].update();
    }
    usernameBox.update();
    displayNameBox.update();
    passwordBox.update();
    rollNumberBox.update();
    createButton.update();
    logInLink.update();
    scroll.endInput();

    for (int i = 0; i < TYPE_COUNT; i++)
    {
        if (typeChips[i].wasClicked())
        {
            selectType(i);
        }
    }
    if (createButton.wasClicked())
    {
        tryCreateAccount();
    }
    if (logInLink.wasClicked())
    {
        manager.goBack();
    }
}

void SignUpScreen::draw(Rectangle area) const
{
    (void)area;
    const Theme& theme = Theme::current();

    scroll.beginDraw();

    // Heading in Inter Bold (like the wordmark on the Login screen).
    Fonts::drawTitle("Join FASTagram", contentX, headingY, Theme::FONT_HEADING,
                     Widget::toRaylib(theme.getTextMain()));
    Fonts::drawText("Create your campus account.", contentX, headingY + Theme::FONT_HEADING + 8.0f,
                    Theme::FONT_BODY, Widget::toRaylib(theme.getTextMuted()));

    drawSectionTitle("ACCOUNT TYPE", contentX, typeTitleY);
    for (int i = 0; i < TYPE_COUNT; i++)
    {
        typeChips[i].draw();
    }

    drawSectionTitle("YOUR DETAILS", contentX, detailsTitleY);
    usernameBox.draw();
    displayNameBox.draw();
    passwordBox.draw();

    if (isStudentSelected())
    {
        rollNumberBox.draw();
        // Only show the format hint while there is no error in its place.
        if (!rollNumberBox.hasError())
        {
            Fonts::drawText("Campus format, for example i26-1234", contentX + 4.0f, rollHintY,
                            Theme::FONT_CAPTION, Widget::toRaylib(theme.getTextMuted()));
        }
    }

    createButton.draw();
    logInLink.draw();

    scroll.endDraw();
    scroll.draw();
}
