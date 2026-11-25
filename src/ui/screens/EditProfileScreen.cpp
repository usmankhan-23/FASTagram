#include "ui/screens/EditProfileScreen.h"

#include "core/Theme.h"
#include "core/ValidationException.h"
#include "ui/screens/ScreenManager.h"

static const int AVATAR_COUNT = 6;

EditProfileScreen::EditProfileScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      changeAvatarButton("Change picture", Button::TEXT),
      nameBox("Display name"),
      bioBox("A few words about you"),
      saveButton("Save", Button::PRIMARY),
      cancelButton("Cancel", Button::SECONDARY),
      avatarChoice(0),
      nameTitleY(0.0f),
      bioTitleY(0.0f)
{
    AppServices& app = services();
    Account* me = app.users.findAccount(app.me());

    // The choices: initials, then the generated avatars.
    avatarChoices.push_back("");
    for (int i = 1; i <= AVATAR_COUNT; i++)
    {
        avatarChoices.push_back("avatars/avatar_" + std::to_string(i) + ".png");
    }

    nameBox.setMaxLength(Account::MAX_DISPLAY_NAME_LENGTH);
    bioBox.setMaxLength(Account::MAX_BIO_LENGTH);
    bioBox.setShowCounter(true);
    if (me != nullptr)
    {
        nameBox.setText(me->getDisplayName());
        bioBox.setText(me->getBio());
        for (std::size_t i = 0; i < avatarChoices.size(); i++)
        {
            if (avatarChoices[i] == me->getAvatarName())
            {
                avatarChoice = static_cast<int>(i);
            }
        }
    }
}

std::string EditProfileScreen::getTitle() const
{
    return "Edit profile";
}

void EditProfileScreen::update(Rectangle area)
{
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = area.y + Theme::SPACE_XL;

    // The preview shows the name being typed and the chosen picture.
    avatarPreview.setName(nameBox.getText());
    avatarPreview.setImage(avatarChoices[avatarChoice]);
    avatarPreview.setBounds({ area.x + (area.width - 88.0f) / 2.0f, y, 88.0f, 88.0f });
    y += 88.0f + Theme::SPACE_S;
    changeAvatarButton.setBounds({ area.x + (area.width - 160.0f) / 2.0f, y, 160.0f, 34.0f });
    y += 34.0f + Theme::SPACE_L;

    nameTitleY = y;
    y += 22.0f;
    nameBox.setBounds({ x, y, width, 46.0f });
    y += 46.0f + 28.0f;
    bioTitleY = y;
    y += 22.0f;
    bioBox.setBounds({ x, y, width, 46.0f });
    y += 46.0f + 32.0f;

    float half = (width - Theme::SPACE_M) / 2.0f;
    cancelButton.setBounds({ x, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
    saveButton.setBounds({ x + half + Theme::SPACE_M, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });

    changeAvatarButton.update();
    nameBox.update();
    bioBox.update();
    saveButton.update();
    cancelButton.update();

    if (changeAvatarButton.wasClicked())
    {
        avatarChoice = (avatarChoice + 1) % static_cast<int>(avatarChoices.size());
    }
    if (cancelButton.wasClicked())
    {
        manager.goBack();
    }
    if (saveButton.wasClicked() || nameBox.wasSubmitted())
    {
        AppServices& app = services();
        Account* me = app.users.findAccount(app.me());
        if (me == nullptr)
        {
            return;
        }
        try
        {
            // The account's validated setters check every value (A4).
            app.users.updateProfile(app.me(), nameBox.getText(), me->getUsername(), bioBox.getText());
            app.users.setAvatar(app.me(), avatarChoices[avatarChoice]);
            manager.showToast("Profile updated");
            manager.goBack();
        }
        catch (const ValidationException& problem)
        {
            nameBox.setError(problem.what());
        }
    }
}

void EditProfileScreen::draw(Rectangle area) const
{
    float x = area.x + Theme::SPACE_L;
    avatarPreview.draw();
    changeAvatarButton.draw();
    drawSectionTitle("DISPLAY NAME", x, nameTitleY);
    nameBox.draw();
    drawSectionTitle("BIO", x, bioTitleY);
    bioBox.draw();
    cancelButton.draw();
    saveButton.draw();
}
