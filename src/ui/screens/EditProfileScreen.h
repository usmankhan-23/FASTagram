#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/TextBox.h"

// EditProfileScreen - change display name, bio and profile picture (A4).
// Opened with "Edit profile" on your own profile; Save returns with the
// back arrow.
//
// The rules for valid names live in the Account class: the UserManager
// passes the new values to the account's VALIDATED SETTERS, and a broken
// rule comes back as a ValidationException shown under the box. Because
// every screen reads the account from the UserManager, the new name and
// picture appear everywhere straight away.
//
// "Change picture" steps through the generated avatars in
// resources/images/avatars (and back to the initials).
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
    std::vector<std::string> avatarChoices;   // "" = initials
    int avatarChoice;
    float nameTitleY;
    float bioTitleY;
};
