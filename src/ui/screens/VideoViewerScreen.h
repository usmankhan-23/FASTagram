#pragma once

#include <string>

#include "ui/screens/Screen.h"
#include "ui/widgets/VideoPlayer.h"

// VideoViewerScreen (B1) - plays ONE video full size, with the player's
// controls (click to pause, drag the bar to jump). Used for video messages
// in chat. The screen only knows the video's ImageStore name; the player
// owns everything it loads and frees it when the screen closes.
class VideoViewerScreen : public Screen
{
public:
    VideoViewerScreen(ScreenManager& screenManager, const std::string& videoName, const std::string& title);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    std::string title;
    VideoPlayer player;
    bool playable;
};
