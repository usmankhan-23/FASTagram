#include "ui/screens/StoryComposerScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/NativeFilePicker.h"
#include "ui/widgets/StoryFrame.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

StoryComposerScreen::StoryComposerScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      hasPicture(false),
      preview(Texture2D{ 0, 0, 0, 0, 0 }),
      hasPreview(false),
      browseButton("Browse computer...", Button::SECONDARY),
      shareButton("Share to story", Button::PRIMARY),
      cancelButton("Cancel", Button::TEXT)
{
    browseButton.setIcon(Icons::PLUS);
    browseButton.setTooltip("Choose a PNG or JPG picture");
}

StoryComposerScreen::~StoryComposerScreen()
{
    dropPreview();
}

std::string StoryComposerScreen::getTitle() const
{
    return "New story";
}

void StoryComposerScreen::dropPreview()
{
    if (hasPreview)
    {
        UnloadTexture(preview);
        hasPreview = false;
    }
}

// The 9:16 story frame, as large as fits above the buttons.
Rectangle StoryComposerScreen::frameRect(Rectangle area) const
{
    float maxHeight = area.height - 140.0f;
    float maxWidth = area.width - Theme::SPACE_L * 2.0f;
    float height = maxHeight;
    float width = height * 9.0f / 16.0f;
    if (width > maxWidth)
    {
        width = maxWidth;
        height = width * 16.0f / 9.0f;
    }
    return { area.x + (area.width - width) / 2.0f, area.y + Theme::SPACE_M, width, height };
}

void StoryComposerScreen::browse()
{
    std::string path;
    if (!NativeFilePicker::choosePicture(GetWindowHandle(), path, "Choose a picture for your story"))
    {
        return;   // Cancel: nothing changes
    }
    receiveFile(path);
}

// The same checks as New post: PNG/JPG only, readable, not too large.
void StoryComposerScreen::receiveFile(const std::string& path)
{
    if (!IsFileExtension(path.c_str(), ".png;.jpg;.jpeg;.PNG;.JPG;.JPEG"))
    {
        manager.showToast("Only PNG and JPG pictures can be used.");
        return;
    }
    Picture chosen = services().images.readPictureFile(path);
    if (chosen.isEmpty())
    {
        if (ErrorState::hasError())
        {
            ErrorState::clear();
        }
        manager.showToast("That picture could not be read.");
        return;
    }
    picture = chosen;           // copy assignment (deep copy)
    hasPicture = true;
    dropPreview();
    preview = StoryFrame::makeTexture(picture);
    hasPreview = preview.id != 0;
}

void StoryComposerScreen::share()
{
    AppServices& app = services();
    std::string imageName = app.images.saveStoryPicture(picture);
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    app.stories.createStory(app.me(), imageName, Time::now());
    if (ErrorState::hasError())
    {
        // Not published: the new file must not stay behind.
        std::string message = ErrorState::getMessage();
        ErrorState::clear();
        app.images.deleteIfUnused(imageName);
        manager.showToast(message);
        return;
    }
    manager.showToast("Added to your story");
    manager.goBack();
}

void StoryComposerScreen::update(Rectangle area)
{
    // A picture dropped on the window is used like a browsed one.
    if (IsFileDropped())
    {
        FilePathList files = LoadDroppedFiles();
        if (files.count > 0)
        {
            receiveFile(files.paths[0]);
        }
        UnloadDroppedFiles(files);
    }

    Rectangle frame = frameRect(area);
    float y = frame.y + frame.height + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    if (hasPicture)
    {
        float half = (width - Theme::SPACE_S) / 2.0f;
        browseButton.setText("Choose another");
        browseButton.setBounds({ area.x + Theme::SPACE_L, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
        shareButton.setBounds({ area.x + Theme::SPACE_L + half + Theme::SPACE_S, y, half,
                                static_cast<float>(Theme::BUTTON_HEIGHT) });
    }
    else
    {
        browseButton.setText("Browse computer...");
        browseButton.setBounds({ area.x + Theme::SPACE_L, y, width, static_cast<float>(Theme::BUTTON_HEIGHT) });
    }
    shareButton.setVisible(hasPicture);
    cancelButton.setBounds({ area.x + Theme::SPACE_L, y + Theme::BUTTON_HEIGHT + Theme::SPACE_S, width, 36.0f });

    browseButton.update();
    shareButton.update();
    cancelButton.update();

    if (browseButton.wasClicked())
    {
        browse();   // waits here until the Windows dialog is closed
    }
    else if (hasPicture && shareButton.wasClicked())
    {
        share();
    }
    else if (cancelButton.wasClicked())
    {
        manager.goBack();   // nothing was saved, so nothing to clean up
    }
}

void StoryComposerScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Rectangle frame = frameRect(area);
    if (hasPreview)
    {
        StoryFrame::drawCovering(preview, frame);
        Widget::drawRoundedOutline(frame, 12.0f, 1.0f, Widget::toRaylib(theme.getHairline()));
        Fonts::drawText("Visible for 24 hours", frame.x + 12.0f, frame.y + frame.height - 26.0f, Theme::FONT_FINE,
                        WHITE, true);
    }
    else
    {
        UiDraw::card(frame, 12.0f);
        Vector2 centre = { frame.x + frame.width / 2.0f, frame.y + frame.height / 2.0f - 30.0f };
        DrawCircleV(centre, 34.0f, Widget::toRaylib(theme.getPrimarySoft()));
        Icons::draw(Icons::PLUS, centre, 26.0f, Widget::toRaylib(theme.getTextMain()));
        Fonts::drawTextCentred("Choose a picture", { frame.x, centre.y + 46.0f, frame.width, 20.0f },
                               Theme::FONT_EMPHASIS, Widget::toRaylib(theme.getTextMain()), true);
        Fonts::drawTextCentred("Browse or drop a PNG / JPG here.", { frame.x, centre.y + 70.0f, frame.width, 16.0f },
                               Theme::FONT_META, Widget::toRaylib(theme.getTextMuted()));
        Fonts::drawTextCentred("Stories disappear after 24 hours.", { frame.x, centre.y + 90.0f, frame.width, 16.0f },
                               Theme::FONT_META, Widget::toRaylib(theme.getTextMuted()));
    }
    browseButton.draw();
    if (shareButton.isVisible())
    {
        shareButton.draw();
    }
    cancelButton.draw();
}
