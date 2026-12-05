#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "raylib.h"

// Fonts loads the Inter font (regular, semi-bold and bold) once at startup and
// gives every widget and screen the same simple way to draw and measure text.
//
// If the Inter files cannot be loaded (missing or damaged), raylib's built-in
// font is used instead, so the program still works - it just looks plainer.
//
// Everything here is STATIC: there is only one set of fonts for the whole
// program, used as Fonts::drawText(...), with no Fonts object needed.
class Fonts
{
public:
    // Call once after the window is open and the working folder is "resources".
    static void load();

    // Call once before the window closes (fonts live in graphics memory).
    static void unload();

    // Draws text with its top-left corner at (x, y).
    static void drawText(const std::string& text, float x, float y, int size,
                         Color colour, bool bold = false);

    // Draws text centred inside a rectangle (both across and down).
    static void drawTextCentred(const std::string& text, Rectangle area, int size,
                                Color colour, bool bold = false);

    // Width in pixels that the text would take up.
    static float measureWidth(const std::string& text, int size, bool bold = false);

    // Screen titles use the heaviest weight, Inter Bold (700). If that file
    // is missing, the semi-bold font is used instead.
    static void drawTitle(const std::string& text, float x, float y, int size, Color colour);
    static void drawTitleCentred(const std::string& text, Rectangle area, int size, Color colour);
    static float measureTitleWidth(const std::string& text, int size);

    // Shortens text with "..." so that it fits into maxWidth.
    static std::string fitText(const std::string& text, float maxWidth, int size,
                               bool bold = false);

    // Splits text into lines that each fit into maxWidth (breaking at spaces).
    static DynamicArray<std::string> wrapText(const std::string& text, float maxWidth,
                                             int size, bool bold = false);

private:
    // Inter is loaded at this size and scaled down when drawn smaller,
    // which keeps small text smooth.
    static const int LOAD_SIZE = 48;

    static const Font& pickFont(bool bold);
    static float spacingFor(int size);

    static Font regularFont;
    static Font boldFont;
    static Font titleFont;
    static bool interLoaded;      // regularFont is Inter (not the built-in font)
    static bool boldLoaded;       // boldFont is Inter SemiBold
    static bool titleLoaded;      // titleFont is Inter Bold
};
