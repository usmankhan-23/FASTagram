#pragma once

#include "raylib.h"

// Icons draws the 18 interface icons listed in handbook section 8 using only
// lines, circles and rings, so no image files are needed and every icon can
// be drawn in any colour (it follows the current theme automatically).
//
// Usage: Icons::draw(Icons::HEART, centre, 24, colour, true);
// All functions are static - there is no Icons object.
class Icons
{
public:
    // A plain enum gives each icon a name; the numbers are not important.
    enum Type
    {
        HOME, SEARCH, PLUS, BELL, USER, HEART, COMMENT, SEND, BOOKMARK,
        BACK, CLOSE, GEAR, DOTS, CHECK, PIN, CALENDAR, MEGAPHONE, USERS
    };

    static const int COUNT = 18;

    // Draws one icon centred on "centre", about "size" pixels wide and tall.
    // "filled" is used by HEART (a liked post) and BOOKMARK.
    static void draw(Type type, Vector2 centre, float size, Color colour, bool filled = false);

    // A short readable name, e.g. "heart".
    static const char* getName(Type type);

    // FASTagram's own app mark (handbook section 8): a camera-lens ring around
    // the letter F, drawn in code so it stays sharp at any size and in any colour.
    static void drawAppMark(Vector2 centre, float size, Color colour);

private:
    // Small drawing helpers shared by the icons.
    static void line(Vector2 start, Vector2 end, float thickness, Color colour);
    static void circleOutline(Vector2 centre, float radius, float thickness, Color colour);
    static void arc(Vector2 centre, float radius, float startAngle, float endAngle,
                    float thickness, Color colour);
    static void drawHeart(Vector2 centre, float size, float thickness, Color colour, bool filled);
    static void drawPerson(Vector2 centre, float size, float thickness, Color colour);
};
