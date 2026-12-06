#pragma once

#include <string>

#include "raylib.h"
#include "ui/widgets/Widget.h"

class VideoReader;

// VideoPlayer (B1) is the widget that PLAYS a video: post detail, reels,
// stories and chat videos all use it.
//
// HOW PLAYBACK WORKS: the player keeps its own clock ("playTime"), which
// moves on by the frame time while playing. Each frame it asks the
// VideoReader for decoded frames until it has the one for that time, and
// copies it into ONE texture on the graphics card (UpdateTexture), which
// draw() shows. So the video runs at its real speed whatever the window's
// frame rate is.
//
// CONTROLS (can be switched off, e.g. for stories): clicking the video
// plays or pauses it; the bar at the bottom shows the progress and can be
// clicked or dragged to jump; the time shows "0:03 / 0:12".
//
// OWNERSHIP: the player OWNS its VideoReader (created with new in load(),
// deleted in unload() and the destructor) and its texture. Copying a
// player would make two owners of both, so copying is not allowed. The
// reader is a pointer so a player can exist with no video loaded.
class VideoPlayer : public Widget
{
public:
    VideoPlayer();
    ~VideoPlayer() override;

    VideoPlayer(const VideoPlayer&) = delete;
    VideoPlayer& operator=(const VideoPlayer&) = delete;

    // Opens a video file (a path such as "videos/posts/video_1.mp4") and
    // shows its first frame, paused. Returns false if it cannot be played;
    // the player then draws "Video unavailable".
    bool load(const std::string& filePath);
    void unload();
    bool isLoaded() const;
    std::string getLoadedPath() const;

    void play();
    void pause();
    void togglePlay();
    bool isPlaying() const;

    void setLooping(bool loop);          // start again at the end (reels)
    // false = no bar, no time and no clicks: the SCREEN controls the player
    // (stories use taps for back/next and have their own progress bars).
    void setShowControls(bool show);
    bool hasFinished() const;            // reached the end (when not looping)

    void seekTo(double seconds);
    double getPosition() const;          // seconds
    double getDuration() const;          // seconds
    float getProgress() const;           // 0..1

    // True in the frame the user clicked the picture (not the controls):
    // the player itself plays/pauses; screens may also react (e.g. reels).
    bool wasPictureClicked() const;

    void update() override;
    void draw() const override;

protected:
    int getHoverCursor() const override;

private:
    void decodeUntil(double seconds, bool showEveryFrame);
    void uploadFrame();
    void startFromBeginning();
    Rectangle getProgressArea() const;
    Rectangle getVideoArea() const;      // the picture fitted inside the bounds

    VideoReader* reader;      // OWNED (new/delete), nullptr = nothing loaded
    std::string loadedPath;
    Texture2D texture;
    bool hasTexture;

    double playTime;          // the player's clock, in seconds
    double pendingTime;       // time of the decoded frame waiting in the reader
    bool hasPending;          // the reader holds a frame not shown yet
    bool endOfVideo;          // the reader has no more frames
    bool playing;
    bool looping;
    bool finished;
    bool showControls;
    bool draggingProgress;
    bool pictureClicked;
};
