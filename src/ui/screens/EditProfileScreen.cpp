#include "ui/screens/EditProfileScreen.h"

#include "core/FileException.h"
#include "core/Theme.h"
#include "core/ValidationException.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/NativeFilePicker.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const int AVATAR_COUNT = 6;
static const float CAPTION_HEIGHT = 20.0f;   // the line under the avatar
static const int PREVIEW_PIXELS = 256;   // the browsed picture is previewed from a small copy

EditProfileScreen::EditProfileScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      changeAvatarButton("Change picture", Button::TEXT),
      browseAvatarButton("Browse computer...", Button::TEXT),
      hasBrowsedPicture(false),
      browsedTexture{ 0, 0, 0, 0, 0 },
      hasBrowsedTexture(false),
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
        bool found = false;
        for (std::size_t i = 0; i < avatarChoices.size(); i++)
        {
            if (avatarChoices[i] == me->getAvatarName())
            {
                avatarChoice = static_cast<int>(i);
                found = true;
            }
        }
        // A picture browsed earlier is not one of the generated avatars: it
        // becomes one more choice, so Save keeps it instead of the initials.
        if (!found)
        {
            avatarChoices.push_back(me->getAvatarName());
            avatarChoice = static_cast<int>(avatarChoices.size()) - 1;
        }
    }
}

EditProfileScreen::~EditProfileScreen()
{
    clearBrowsedPicture();   // frees the preview texture
}

std::string EditProfileScreen::getTitle() const
{
    return "Edit profile";
}

// B10: the Windows "Open" dialog (the same NativeFilePicker as New post).
void EditProfileScreen::browseForAvatar()
{
    std::string path;
    if (NativeFilePicker::choosePicture(GetWindowHandle(), path))
    {
        receiveAvatarFile(path);
    }
    // Cancel: nothing changes.
}

void EditProfileScreen::receiveAvatarFile(const std::string& path)
{
    if (!IsFileExtension(path.c_str(), ".png;.jpg;.jpeg;.PNG;.JPG;.JPEG"))
    {
        manager.showToast("Only PNG and JPG pictures can be used.");
        return;
    }
    Picture picture = services().images.readPictureFile(path);
    if (picture.isEmpty())
    {
        manager.showToast("That picture could not be read.");
        return;   // the previous choice stays
    }

    clearBrowsedPicture();
    browsedPicture = picture.cropSquare(1.0f, 0.0f, 0.0f);   // what Save will store
    hasBrowsedPicture = true;

    // The preview is a texture made from a small copy. raylib's Image only
    // BORROWS the bytes here; LoadTextureFromImage makes its own copy.
    Picture small = browsedPicture.shrunkTo(PREVIEW_PIXELS);
    Image image;
    image.data = const_cast<unsigned char*>(small.getBytes());
    image.width = small.getWidth();
    image.height = small.getHeight();
    image.mipmaps = 1;
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    browsedTexture = LoadTextureFromImage(image);
    SetTextureFilter(browsedTexture, TEXTURE_FILTER_BILINEAR);
    hasBrowsedTexture = browsedTexture.id != 0;
}

void EditProfileScreen::clearBrowsedPicture()
{
    if (hasBrowsedTexture)
    {
        UnloadTexture(browsedTexture);
        hasBrowsedTexture = false;
    }
    browsedPicture = Picture();
    hasBrowsedPicture = false;
}

void EditProfileScreen::save()
{
    AppServices& app = services();
    Account* me = app.users.findAccount(app.me());
    if (me == nullptr)
    {
        return;
    }
    std::string oldAvatar = me->getAvatarName();
    try
    {
        // The account's validated setters check every value (A4). This runs
        // first, so a wrong name never leaves a saved picture behind.
        app.users.updateProfile(app.me(), nameBox.getText(), me->getUsername(), bioBox.getText());
    }
    catch (const ValidationException& problem)
    {
        nameBox.setError(problem.what());
        return;
    }

    std::string newAvatar = avatarChoices[avatarChoice];
    if (hasBrowsedPicture)
    {
        try
        {
            // The ImageStore makes the 128 x 128 PNG in images/avatars.
            newAvatar = app.images.saveAvatarPicture(browsedPicture, app.me());
        }
        catch (const FileException& problem)
        {
            manager.showToast(problem.what());
            return;   // the old picture stays
        }
    }
    app.users.setAvatar(app.me(), newAvatar);

    // A picture browsed earlier that this account no longer uses is removed
    // (generated sample avatars are never deleted).
    if (oldAvatar != newAvatar)
    {
        app.images.deleteUploadedAvatar(oldAvatar);
        TextureCache::forget(oldAvatar);
    }
    manager.showToast("Profile updated");
    manager.goBack();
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
    y += CAPTION_HEIGHT;   // the "which picture" line under the avatar (drawn in draw())
    // "Change picture" and "Browse computer..." side by side, centred.
    float changeWidth = 150.0f;
    float browseWidth = 170.0f;
    float buttonsX = area.x + (area.width - changeWidth - Theme::SPACE_S - browseWidth) / 2.0f;
    changeAvatarButton.setBounds({ buttonsX, y, changeWidth, 34.0f });
    browseAvatarButton.setBounds({ buttonsX + changeWidth + Theme::SPACE_S, y, browseWidth, 34.0f });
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
    browseAvatarButton.update();
    nameBox.update();
    bioBox.update();
    saveButton.update();
    cancelButton.update();

    if (changeAvatarButton.wasClicked())
    {
        if (hasBrowsedPicture)
        {
            // First click after browsing: drop the browsed picture and show
            // the current selection again (no jump to the next avatar).
            clearBrowsedPicture();
        }
        else
        {
            avatarChoice = (avatarChoice + 1) % static_cast<int>(avatarChoices.size());
        }
    }
    if (browseAvatarButton.wasClicked())
    {
        browseForAvatar();       // waits here until the dialog is closed
    }
    if (cancelButton.wasClicked())
    {
        manager.goBack();        // nothing was saved; the destructor frees the preview
    }
    if (saveButton.wasClicked() || nameBox.wasSubmitted())
    {
        save();
    }
}

void EditProfileScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;

    // Is the picture on screen different from the saved one? (Only Save keeps it.)
    std::string savedAvatar = "";
    Account* me = services().users.findAccount(services().me());
    if (me != nullptr)
    {
        savedAvatar = me->getAvatarName();
    }
    bool pictureChanged = hasBrowsedPicture || avatarChoices[avatarChoice] != savedAvatar;

    // A thin ring around the avatar; orange while the new picture is not saved yet.
    Rectangle box = avatarPreview.getBounds();
    Vector2 centre = { box.x + box.width / 2.0f, box.y + box.height / 2.0f };
    float radius = box.width / 2.0f;
    if (pictureChanged)
    {
        DrawRing(centre, radius + 3.0f, radius + 5.0f, 0.0f, 360.0f, 64, Widget::toRaylib(theme.getAccent()));
    }
    else
    {
        DrawRing(centre, radius + 3.0f, radius + 4.0f, 0.0f, 360.0f, 64, Widget::toRaylib(theme.getHairline()));
    }

    if (hasBrowsedTexture)
    {
        // The browsed picture, not yet saved, as the same circle as an Avatar.
        TextureCache::drawTextureCircle(browsedTexture, centre, radius);
    }
    else
    {
        avatarPreview.draw();
    }

    // Under the avatar: which picture is chosen, and whether it still needs Save.
    std::string caption = "";
    std::string choice = avatarChoices[avatarChoice];
    if (hasBrowsedPicture)
    {
        caption = "Picture from your computer";
    }
    else if (choice.empty())
    {
        caption = "Initials";
    }
    else if (avatarChoice <= AVATAR_COUNT)
    {
        caption = "Avatar " + std::to_string(avatarChoice) + " of " + std::to_string(AVATAR_COUNT);
    }
    else
    {
        caption = "Your uploaded picture";
    }
    Color captionColour = Widget::toRaylib(theme.getTextMuted());
    if (pictureChanged)
    {
        caption += "  -  not saved yet";
        captionColour = Widget::toRaylib(theme.getAccent());
    }
    Fonts::drawTextCentred(caption, { area.x, box.y + box.height + Theme::SPACE_S, area.width, CAPTION_HEIGHT },
                           Theme::FONT_META, captionColour);

    changeAvatarButton.draw();
    browseAvatarButton.draw();

    // A hairline between the picture area and the form.
    Rectangle buttons = changeAvatarButton.getBounds();
    UiDraw::hairline(x, buttons.y + buttons.height + Theme::SPACE_L / 2.0f, width);

    drawSectionTitle("DISPLAY NAME", x, nameTitleY);
    nameBox.draw();
    drawSectionTitle("BIO", x, bioTitleY);
    bioBox.draw();
    cancelButton.draw();
    saveButton.draw();
}
