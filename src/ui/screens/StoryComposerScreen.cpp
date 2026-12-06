#include "ui/screens/StoryComposerScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "services/ImageStore.h"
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
      browseButton("Picture...", Button::SECONDARY),
      videoButton("Video...", Button::SECONDARY),
      shareButton("Share to story", Button::PRIMARY),
      cancelButton("Cancel", Button::TEXT)
{
    browseButton.setIcon(Icons::PLUS);
    browseButton.setTooltip("Choose a PNG or JPG picture");
    videoButton.setIcon(Icons::PLUS);
    videoButton.setTooltip("Choose a video of up to 30 seconds");
    videoPreview.setShowControls(false);
    videoPreview.setLooping(true);
}

StoryComposerScreen::~StoryComposerScreen()
{
    dropPreview();
    discardVideo();   // a video that was never shared leaves no files behind
}

bool StoryComposerScreen::hasChoice() const
{
    return hasPicture || !video.isEmpty();
}

void StoryComposerScreen::browseVideo()
{
    std::string path;
    if (NativeFilePicker::chooseVideo(GetWindowHandle(), path, "Choose a video for your story"))
    {
        receiveVideo(path);
    }
}

// B1: checked and copied now; a picture chosen earlier is replaced.
void StoryComposerScreen::receiveVideo(const std::string& path)
{
    discardVideo();
    VideoClip clip = services().images.importVideo(path, "stories", ImageStore::MAX_STORY_VIDEO_SECONDS);
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    video = clip;
    hasPicture = false;
    dropPreview();
    if (videoPreview.load(services().images.getFilePath(video.getVideoName())))
    {
        videoPreview.play();
    }
}

void StoryComposerScreen::discardVideo()
{
    videoPreview.unload();   // the file must be closed before it can be deleted
    if (video.isEmpty())
    {
        return;
    }
    services().images.deleteIfUnused(video.getVideoName());
    services().images.deleteIfUnused(video.getThumbnailName());
    video = VideoClip();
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
    float maxHeight = area.height - 190.0f;   // room for two rows of buttons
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
    discardVideo();             // a picture replaces an unshared video
    dropPreview();
    preview = StoryFrame::makeTexture(picture);
    hasPreview = preview.id != 0;
}

void StoryComposerScreen::share()
{
    AppServices& app = services();
    if (!video.isEmpty())
    {
        // B1: the files were imported when the video was chosen.
        app.stories.createVideoStory(app.me(), video, Time::now());
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
            return;   // kept: Cancel or back still removes the files
        }
        videoPreview.unload();
        video = VideoClip();   // now the story's: the destructor must not delete it
        manager.showToast("Added to your story");
        manager.goBack();
        return;
    }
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
            if (ImageStore::isVideoName(files.paths[0]))
            {
                receiveVideo(files.paths[0]);   // B1
            }
            else
            {
                receiveFile(files.paths[0]);
            }
        }
        UnloadDroppedFiles(files);
    }

    Rectangle frame = frameRect(area);
    float y = frame.y + frame.height + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    // Picture... and Video... side by side; Share below once something is chosen.
    float half = (width - Theme::SPACE_S) / 2.0f;
    browseButton.setBounds({ area.x + Theme::SPACE_L, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
    videoButton.setBounds({ area.x + Theme::SPACE_L + half + Theme::SPACE_S, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
    y += Theme::BUTTON_HEIGHT + Theme::SPACE_S;
    shareButton.setBounds({ area.x + Theme::SPACE_L, y, width, static_cast<float>(Theme::BUTTON_HEIGHT) });
    shareButton.setVisible(hasChoice());
    if (hasChoice())
    {
        y += Theme::BUTTON_HEIGHT + Theme::SPACE_S;
    }
    cancelButton.setBounds({ area.x + Theme::SPACE_L, y, width, 36.0f });
    videoPreview.setBounds(frame);

    browseButton.update();
    videoButton.update();
    shareButton.update();
    cancelButton.update();
    if (videoPreview.isLoaded())
    {
        videoPreview.update();   // keeps the preview playing (no controls)
    }

    if (browseButton.wasClicked())
    {
        videoPreview.pause();
        browse();   // waits here until the Windows dialog is closed
        videoPreview.play();
    }
    else if (videoButton.wasClicked())
    {
        videoPreview.pause();
        browseVideo();
        videoPreview.play();
    }
    else if (hasChoice() && shareButton.wasClicked())
    {
        share();
    }
    else if (cancelButton.wasClicked())
    {
        manager.goBack();   // the destructor removes an unshared video's files
    }
}

void StoryComposerScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Rectangle frame = frameRect(area);
    if (videoPreview.isLoaded())
    {
        videoPreview.draw();   // B1: the chosen video, playing
        Widget::drawRoundedOutline(frame, 12.0f, 1.0f, Widget::toRaylib(theme.getHairline()));
        Fonts::drawText("Video " + video.getDurationLabel() + " - visible for 24 hours", frame.x + 12.0f,
                        frame.y + frame.height - 26.0f, Theme::FONT_FINE, WHITE, true);
    }
    else if (hasPreview)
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
        Fonts::drawTextCentred("Choose a picture or video", { frame.x, centre.y + 46.0f, frame.width, 20.0f },
                               Theme::FONT_EMPHASIS, Widget::toRaylib(theme.getTextMain()), true);
        Fonts::drawTextCentred("Browse, or drop a picture or video here.", { frame.x, centre.y + 70.0f, frame.width, 16.0f },
                               Theme::FONT_META, Widget::toRaylib(theme.getTextMuted()));
        Fonts::drawTextCentred("Stories disappear after 24 hours.", { frame.x, centre.y + 90.0f, frame.width, 16.0f },
                               Theme::FONT_META, Widget::toRaylib(theme.getTextMuted()));
    }
    browseButton.draw();
    videoButton.draw();
    if (shareButton.isVisible())
    {
        shareButton.draw();
    }
    cancelButton.draw();
}
