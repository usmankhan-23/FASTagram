#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/VideoPlayer.h"

// ReelsScreen (B1) - video posts, one at a time, filling the screen.
//
// - The list is every video post the viewer may discover (PostManager::
//   getReels, which asks the one VisibilityRule), newest first. Opened from
//   a video in a feed it starts at that video.
// - The reel plays and loops by itself. Click: pause / play. Double-click:
//   like (with the big heart). Mouse wheel, Up/Down arrows or the arrows
//   on the right: previous / next reel. Space: pause / play.
// - The right column: like (with the count), comments (opens the post),
//   share (I4) - the SAME managers as a feed card, so notifications,
//   activity log and counts all follow.
//
// The screen keeps only post Ids. Every frame it checks the current post
// still exists and may be seen (deleted, blocked or made private while
// open -> it is skipped). ONE VideoPlayer is reused: moving to another reel
// loads that reel's video into it.
class ReelsScreen : public Screen
{
public:
    // startPostId = the reel to show first (-1 = the newest).
    ReelsScreen(ScreenManager& screenManager, int startPostId);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void reloadList();
    bool currentIsAvailable() const;
    void showReel(std::size_t index);
    void moveBy(int step);
    void layout(Rectangle area);

    DynamicArray<int> reelIds;
    std::size_t current;
    int shownPostId;            // the reel loaded into the player (-1 = none)
    bool videoProblem;

    VideoPlayer player;
    Avatar authorAvatar;
    Button authorButton;
    Button likeButton;
    Button commentButton;
    Button shareButton;
    Button upButton;
    Button downButton;

    // Copies for drawing (refreshed every frame from the managers).
    std::string authorName;
    std::string caption;
    int likeCount;
    bool liked;
    int commentCount;

    float wheelCooldown;        // one wheel "flick" moves one reel
    float secondsSinceClick;    // for the double-click like
    float bigHeartSeconds;      // the big heart after a double-click like
};
