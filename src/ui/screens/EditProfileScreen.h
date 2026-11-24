#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/TextBox.h"

// EditProfileScreen - change display name, bio and avatar (feature A4).
// Opened with "Edit profile" on your own profile; Save returns with the
// back arrow. Because every screen reads the account from one place, the
// new name appears everywhere straight away.
//
// Stage 2: the avatar is shown with initials; choosing a picture is
// connected to the ImageStore in Stage 3. The rules for valid names belong
// to the Account class (validated setters) in Stage 3.
class EditProfileScreen : public Screen
{
public:
    explicit EditProfileScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    Avatar avatarPreview;
    Button changeAvatarButton;
    TextBox nameBox;
    TextBox bioBox;
    Button saveButton;
    Button cancelButton;
    float nameTitleY;
    float bioTitleY;
};
