#include "ui/screens/EditProfileScreen.h"

#include "core/Theme.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"

EditProfileScreen::EditProfileScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      changeAvatarButton("Change picture", Button::TEXT),
      nameBox("Display name"),
      bioBox("A few words about you"),
      saveButton("Save", Button::PRIMARY),
      cancelButton("Cancel", Button::SECONDARY),
      nameTitleY(0.0f),
      bioTitleY(0.0f)
{
    int me = SampleContent::getCurrentUser();
    nameBox.setMaxLength(40);
    nameBox.setText(SampleContent::getPersonName(me));
    bioBox.setMaxLength(150);
    bioBox.setShowCounter(true);
    bioBox.setText(SampleContent::getPersonBio(me));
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

    // The preview shows the name being typed, so the initials update live.
    avatarPreview.setName(nameBox.getText());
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
        manager.showToast("Profile pictures are connected to the ImageStore in Stage 3.");
    }
    if (cancelButton.wasClicked())
    {
        manager.goBack();
    }
    if (saveButton.wasClicked() || nameBox.wasSubmitted())
    {
        if (nameBox.getText().empty())
        {
            nameBox.setError("Your display name cannot be empty.");
            return;
        }
        int me = SampleContent::getCurrentUser();
        SampleContent::setPersonName(me, nameBox.getText());
        SampleContent::setPersonBio(me, bioBox.getText());
        manager.showToast("Profile updated");
        manager.goBack();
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
