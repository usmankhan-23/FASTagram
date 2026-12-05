#pragma once

#include "raylib.h"
#include "core/Picture.h"

// StoryFrame holds the small drawing helpers shared by the story screens.
// All functions are static (like UiDraw) and only draw or convert.
class StoryFrame
{
public:
    // Copies a Picture's pixels into graphics memory. The CALLER owns the
    // returned texture and must UnloadTexture() it (id 0 = failed).
    static Texture2D makeTexture(const Picture& picture);

    // Draws a texture so that it fills "frame" completely, cutting off what
    // does not fit (like a phone story) and keeping the picture's shape.
    static void drawCovering(const Texture2D& texture, Rectangle frame);
};
