#pragma once

#include <string>

#include "raylib.h"

// UiDraw collects the small drawing "recipes" of the FASTagram design
// system, so every screen draws cards, shadows and dividers the same way.
//
// All functions are static (like Fonts and Icons) and only DRAW: they never
// load files or allocate memory, so they are safe to call every frame.
//
// Colours come from the current Theme unless a colour is passed in.
class UiDraw
{
public:
    // A card: a rounded surface with a hairline border (Threads style).
    static void card(Rectangle area, float radius);

    // A raised card (dialogs, menus, toasts): an "elevated" surface with a
    // soft shadow under it.
    static void raisedCard(Rectangle area, float radius);

    // A soft shadow made of several see-through rounded rectangles, each a
    // little bigger and fainter than the one before. "strength" 0..1.
    static void softShadow(Rectangle area, float radius, float strength);

    // A thin horizontal divider line in the theme's hairline colour.
    static void hairline(float x, float y, float width);

    // A ring whose colour flows around it through "colourCount" colours
    // (e.g. orange -> pink -> purple -> blue). "rotationDegrees" turns the
    // gradient, so increasing it slowly makes the ring "spin".
    // Drawn as many short ring pieces, so no texture is needed.
    static void gradientRing(Vector2 centre, float innerRadius, float outerRadius,
                             const Color* colours, int colourCount, float rotationDegrees,
                             float opacity);

    // A rectangle grown or shrunk around its centre (scale 1.0 = unchanged).
    // Used for the "press" effect: the button LOOKS smaller, but its click
    // area (its bounds) stays exactly the same.
    static Rectangle scaleAroundCentre(Rectangle area, float scale);

    // Mixes two colours: amount 0 = first, 1 = second.
    static Color mixColours(Color first, Color second, float amount);

    // The same colour with its opacity multiplied by "opacity" (0..1).
    static Color fade(Color colour, float opacity);

    // B1: a "play" triangle inside a dark see-through circle.
    static void playButton(Vector2 centre, float radius);

    // B1: what marks a picture as a VIDEO thumbnail - a play button in the
    // middle and the length ("0:12") in a dark pill in the top-right corner.
    // An empty label leaves the pill out.
    static void videoMark(Rectangle picture, const std::string& durationLabel);
};
