#pragma once

#include <string>

#include "raylib.h"
#include "core/MessagePainter.h"

// BubblePainter is the UI's drawing context for chat messages (feature M2).
//
// A message paints itself by calling paintText() or paintPicture() on a
// MessagePainter; it never knows about raylib. This class implements those
// two functions in two passes:
//   1. MEASURE: the screen calls message.paint(painter) with measuring on;
//      the painter only works out how big the bubble must be.
//   2. DRAW:    later the screen gives the painter the bubble's place and
//      calls message.paint(painter) again; now it really draws.
// So the chat screen never asks which kind of message it holds.
class BubblePainter : public MessagePainter
{
public:
    static const int MESSAGE_FONT = 15;
    static const int PADDING = 12;
    static const int PHOTO_SIZE = 180;

    // Measuring: "maxWidth" is the widest a bubble may be.
    BubblePainter(float maxWidth, bool mine);

    // Switches to drawing inside "bubble".
    void startDrawing(Rectangle bubble);

    float getWidth() const;
    float getHeight() const;

    void paintText(const std::string& text) override;
    void paintPicture(const std::string& imageName) override;

private:
    float maxWidth;
    bool mine;
    bool drawing;
    Rectangle bubble;
    float width;
    float height;
};
