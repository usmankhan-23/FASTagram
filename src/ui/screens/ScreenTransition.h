#pragma once

#include "raylib.h"

// ScreenTransition animates the change from one screen to the next
// (about 0.25 s), WITHOUT changing how the ScreenManager opens and closes
// screens. It only works with pictures of the screens:
//
//   1. On a frame where the ScreenManager is about to open, close or switch
//      a screen, it first draws the CURRENT screen once into "oldFrame"
//      (a snapshot), then lets its normal navigation code run as before.
//      (When going back, the old screen is deleted straight away - the
//      snapshot is what lets it still slide away on screen.)
//   2. For the next 0.25 s it draws the NEW screen into "newFrame" every
//      frame, and shows the two pictures moving:
//        PUSH (a screen opens)  - the new screen slides in from the right,
//                                 the old one moves a little left and dims;
//        POP  (back / Esc)      - the same, in reverse;
//        FADE (tabs, log in/out)- the old picture fades out over the new one.
//   3. Then it stops and the screen is drawn normally again.
//
// The new screen is fully working from the first frame (clicks go to it as
// before); only its picture is moving.
//
// RESOURCES: the two render textures (pictures in graphics memory) are made
// once, the first time a transition runs, and made again only if the window
// size changes. unloadTextures() frees them; the Application calls it before
// closing the window. Everything is STATIC (one transition at a time, like
// the one TextureCache), so the ScreenManager's const draw() can use it.
class ScreenTransition
{
public:
    enum Kind { PUSH, POP, FADE };

    // Step 1: draw the current screen between these two calls.
    static void beginCapture();
    static void endCapture(Kind kind);

    // Stops a transition that turned out not to be needed (nothing changed).
    static void cancel();

    // Moves the animation on. Call once per frame.
    static void update(float seconds);
    static bool isRunning();

    // Step 2: draw the new screen between these two calls, then drawComposite().
    static void beginNewFrame();
    static void endNewFrame();
    static void drawComposite(Rectangle column);

    static void unloadTextures();

private:
    static bool makeTexturesFit();   // (re)creates the textures for the window size
    static void drawFrame(const RenderTexture2D& frame, float offsetX, float opacity);

    static constexpr float DURATION = 0.25f;

    static RenderTexture2D oldFrame;
    static RenderTexture2D newFrame;
    static bool texturesLoaded;
    static int textureWidth;
    static int textureHeight;

    static Kind kind;
    static float elapsed;
    static bool running;
};
