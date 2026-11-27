#include "ui/screens/ScreenTransition.h"

#include "ui/widgets/Easing.h"

// How far the screen underneath moves (as a share of the column width) and
// how much it is dimmed while another screen slides over it.
static const float UNDER_SHIFT = 0.25f;
static const float UNDER_DIM = 0.35f;

RenderTexture2D ScreenTransition::oldFrame = {};
RenderTexture2D ScreenTransition::newFrame = {};
bool ScreenTransition::texturesLoaded = false;
int ScreenTransition::textureWidth = 0;
int ScreenTransition::textureHeight = 0;
ScreenTransition::Kind ScreenTransition::kind = ScreenTransition::FADE;
float ScreenTransition::elapsed = 0.0f;
bool ScreenTransition::running = false;

bool ScreenTransition::makeTexturesFit()
{
    int width = GetScreenWidth();
    int height = GetScreenHeight();
    if (width <= 0 || height <= 0)
    {
        return false;
    }
    if (texturesLoaded && width == textureWidth && height == textureHeight)
    {
        return true;   // already the right size: reuse them
    }

    // First use, or the window was resized: (re)create both textures.
    unloadTextures();
    oldFrame = LoadRenderTexture(width, height);
    newFrame = LoadRenderTexture(width, height);
    texturesLoaded = IsRenderTextureValid(oldFrame) && IsRenderTextureValid(newFrame);
    textureWidth = width;
    textureHeight = height;
    return texturesLoaded;
}

void ScreenTransition::unloadTextures()
{
    if (texturesLoaded)
    {
        UnloadRenderTexture(oldFrame);
        UnloadRenderTexture(newFrame);
    }
    texturesLoaded = false;
    running = false;
}

void ScreenTransition::beginCapture()
{
    if (!makeTexturesFit())
    {
        return;
    }
    BeginTextureMode(oldFrame);
    ClearBackground(BLANK);
}

void ScreenTransition::endCapture(Kind newKind)
{
    if (!texturesLoaded)
    {
        return;
    }
    EndTextureMode();
    kind = newKind;
    elapsed = 0.0f;
    running = true;
}

void ScreenTransition::cancel()
{
    running = false;
}

void ScreenTransition::update(float seconds)
{
    if (!running)
    {
        return;
    }
    // A resized window would make the snapshot the wrong size: just stop.
    if (GetScreenWidth() != textureWidth || GetScreenHeight() != textureHeight)
    {
        running = false;
        return;
    }
    elapsed += seconds;
    if (elapsed >= DURATION)
    {
        running = false;
    }
}

bool ScreenTransition::isRunning()
{
    return running;
}

void ScreenTransition::beginNewFrame()
{
    BeginTextureMode(newFrame);
    ClearBackground(BLANK);
}

void ScreenTransition::endNewFrame()
{
    EndTextureMode();
}

// Draws a whole-window picture moved sideways by offsetX. Render textures are
// stored upside down in graphics memory, so the source height is negative.
void ScreenTransition::drawFrame(const RenderTexture2D& frame, float offsetX, float opacity)
{
    Rectangle source = { 0.0f, 0.0f, (float)textureWidth, -(float)textureHeight };
    Rectangle target = { offsetX, 0.0f, (float)textureWidth, (float)textureHeight };
    Color tint = { 255, 255, 255, static_cast<unsigned char>(255.0f * opacity) };
    DrawTexturePro(frame.texture, source, target, { 0.0f, 0.0f }, 0.0f, tint);
}

void ScreenTransition::drawComposite(Rectangle column)
{
    float progress = Easing::easeOutCubic(elapsed / DURATION);
    float width = column.width;

    // Only the app column may show moving pictures.
    BeginScissorMode((int)column.x, (int)column.y, (int)column.width, (int)column.height);
    if (kind == PUSH)
    {
        // Old screen moves a little left and dims; new screen slides in from the right.
        drawFrame(oldFrame, -UNDER_SHIFT * width * progress, 1.0f);
        DrawRectangleRec(column, Color{ 0, 0, 0, static_cast<unsigned char>(255.0f * UNDER_DIM * progress) });
        drawFrame(newFrame, (1.0f - progress) * width, 1.0f);
    }
    else if (kind == POP)
    {
        // The reverse: the screen underneath comes back, the old one slides out to the right.
        drawFrame(newFrame, -UNDER_SHIFT * width * (1.0f - progress), 1.0f);
        DrawRectangleRec(column, Color{ 0, 0, 0, static_cast<unsigned char>(255.0f * UNDER_DIM * (1.0f - progress)) });
        drawFrame(oldFrame, progress * width, 1.0f);
    }
    else
    {
        // FADE: the new screen underneath, the old picture fading out on top.
        drawFrame(newFrame, 0.0f, 1.0f);
        drawFrame(oldFrame, 0.0f, 1.0f - progress);
    }
    EndScissorMode();
}
