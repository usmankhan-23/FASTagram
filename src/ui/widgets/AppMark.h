#pragma once

#include "raylib.h"

// AppMark draws FASTagram's logo: an "F" built out of three rounded parts.
//
// The design (our own, "Composition": the F HAS-A stem, a top bar and a
// middle bar - just like a class built out of smaller objects) is defined on
// a 200 x 200 grid. The three parts are stored below in those grid units and
// scaled to whatever size is asked for, so the mark is sharp at any size:
//   stem       x 46, y 24, 40 x 152   orange
//   top bar    x 92, y 24, 68 x 38    pink
//   middle bar x 92, y 90, 50 x 34    yellow
//   every corner radius is 10.
//
// Colours come from the Theme (brighter on dark, deeper on light), so the
// mark follows the light/dark switch like everything else.
//
// The thin gap between the stem and the bars is the "seam" of the design:
// nothing is drawn there, so the background shows through it. That keeps
// the seam correct on ANY background (black, white or the app-icon tile).
//
// All functions are static: there is no AppMark object (like Icons and Fonts).
class AppMark
{
public:
    // Draws the mark centred on "centre", "size" pixels wide and tall,
    // in the current theme's colours. "opacity" (0..1) is for fading in.
    static void draw(Vector2 centre, float size, float opacity = 1.0f);

    // The same with chosen colours (used by the icon exporter, which draws
    // the dark version on the app-icon tile whatever the current theme is).
    static void drawWithColours(Vector2 centre, float size, Color stem, Color top, Color middle);

    // All three parts in one colour (monochrome version).
    static void drawMono(Vector2 centre, float size, Color colour);

    // The "draws itself" intro on the Login screen. progress goes 0 -> 1:
    // the stem grows downwards first, then the top bar and the middle bar
    // grow to the right, each starting a little after the one before.
    // At progress 1 it looks exactly like draw().
    static void drawReveal(Vector2 centre, float size, float progress);

private:
    // One part of the mark, given in 200-grid units, turned into a screen
    // rectangle for a mark of "size" pixels centred on "centre".
    static Rectangle toScreen(Vector2 centre, float size, float x, float y, float width, float height);

    static const float GRID;   // the design grid: 200 x 200
};
