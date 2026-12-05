#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "core/Picture.h"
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
// rule comes back as a validation error shown under the box. Because
// every screen reads the account from the UserManager, the new name and
// picture appear everywhere straight away.
//
// "Change picture" steps through the generated avatars in
// resources/images/avatars (and back to the initials).
// "Browse computer..." (bonus B10, the same NativeFilePicker as New post)
// picks a PNG/JPG from anywhere. It is previewed first; only Save turns it
// into a 128 x 128 PNG in resources/images/avatars (the ImageStore does
// that) and gives it to the account. Cancel keeps the old picture.
//
// OWNERSHIP: the preview texture of a browsed picture (graphics memory)
// belongs to this screen; it is unloaded when replaced and in the destructor.
class EditProfileScreen : public Screen
{
public:
    explicit EditProfileScreen(ScreenManager& screenManager);
    ~EditProfileScreen() override;

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void browseForAvatar();                            // B10: the Windows Open dialog
    void receiveAvatarFile(const std::string& path);   // checks, reads and previews the file
    void clearBrowsedPicture();
    void save();

    Avatar avatarPreview;
    Button changeAvatarButton;
    Button browseAvatarButton;

    // A picture browsed from the computer, waiting for Save (square crop).
    Picture browsedPicture;
    bool hasBrowsedPicture;
    Texture2D browsedTexture;     // OWNED: its preview (graphics memory)
    bool hasBrowsedTexture;

    TextBox nameBox;
    TextBox bioBox;
    Button saveButton;
    Button cancelButton;
    DynamicArray<std::string> avatarChoices;   // "" = initials
    int avatarChoice;
    float nameTitleY;
    float bioTitleY;
};
