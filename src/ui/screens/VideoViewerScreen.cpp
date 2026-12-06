#include "ui/screens/VideoViewerScreen.h"

#include "ui/widgets/Icons.h"

VideoViewerScreen::VideoViewerScreen(ScreenManager& screenManager, const std::string& videoName,
                                     const std::string& screenTitle)
    : Screen(screenManager),
      title(screenTitle),
      playable(false)
{
    playable = player.load(services().images.getFilePath(videoName));
    if (playable)
    {
        player.play();
    }
}

std::string VideoViewerScreen::getTitle() const
{
    return title;
}

void VideoViewerScreen::update(Rectangle area)
{
    if (!playable)
    {
        return;
    }
    player.setBounds(area);
    player.update();
    if (IsKeyPressed(KEY_SPACE))
    {
        player.togglePlay();
    }
}

void VideoViewerScreen::draw(Rectangle area) const
{
    if (!playable)
    {
        drawEmptyState(area, Icons::CLOSE, "Video unavailable",
                       "It was unsent or deleted, or this computer cannot play it.");
        return;
    }
    player.draw();
}
