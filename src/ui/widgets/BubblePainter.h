#pragma once

#include <string>

#include "raylib.h"
#include "core/MessagePainter.h"

class AppServices;

// BubblePainter is the UI's drawing context for chat messages (feature M2).
//
// A message paints itself by calling one function of a MessagePainter
// (paintText, paintPicture, paintSharedPost, paintStoryReply, paintUnsent);
// it never knows about raylib. This class implements those functions in
// two passes:
//   1. MEASURE: the screen calls message.paint(painter) with measuring on;
//      the painter only works out how big the bubble must be.
//   2. DRAW:    later the screen gives the painter the bubble's place and
//      calls message.paint(painter) again; now it really draws.
// So the chat screen never asks which kind of message it holds.
//
// A shared post (I4) or a story reply (S4) only holds an Id, so the painter
// is given the services (by reference - it does not own them) and the
// viewer's Id: it looks the post or story up with the SAME visibility rules
// as everywhere else and shows "unavailable" when it is gone or hidden.
class BubblePainter : public MessagePainter
{
public:
    static const int MESSAGE_FONT = 15;
    static const int PADDING = 12;
    static const int PHOTO_SIZE = 180;
    static const int SHARED_WIDTH = 220;
    static const int STORY_THUMB_WIDTH = 72;
    static const int STORY_THUMB_HEIGHT = 112;

    // Measuring: "maxWidth" is the widest a bubble may be.
    BubblePainter(const AppServices& app, int viewerId, float maxWidth, bool mine);

    // Switches to drawing inside "bubble".
    void startDrawing(Rectangle bubble);

    float getWidth() const;
    float getHeight() const;

    void paintText(const std::string& text) override;
    void paintPicture(const std::string& imageName) override;
    void paintVideo(const VideoClip& clip) override;   // B1
    void paintSharedPost(int postId) override;
    void paintStoryReply(int storyId, int storyOwnerId, const std::string& storyImageName,
                         const std::string& text) override;
    void paintUnsent() override;

private:
    // Draws (or measures) a text bubble whose top-left is at "top".
    void textBubble(const std::string& text, float top);

    const AppServices& services;
    int viewerId;
    float maxWidth;
    bool mine;
    bool drawing;
    Rectangle bubble;
    float width;
    float height;
};
