#pragma once

#include "core/ThemeColour.h"

// Theme holds FASTagram's design system: the colours of the current theme
// (light or dark) and the fixed sizes used by every screen and widget.
//
// Feature T1 (light and dark theme):
// - There are exactly two Theme objects: lightTheme and darkTheme.
//   They are STATIC MEMBERS - they belong to the class, not to any object,
//   so the whole program shares them without a global variable.
// - Theme::current() returns whichever one is active.
// - Widgets and screens ask Theme::current() for colours EVERY time they
//   draw and never keep their own copy. So when the theme is switched,
//   everything uses the new colours in the very next frame.
//
// Light mode is the default.
class Theme
{
public:
    // --- Switching the theme (static: called as Theme::setDarkMode(true)) ---
    static const Theme& current();
    static bool isDarkMode();
    static void setDarkMode(bool darkMode);

    // --- Colours (const: reading a colour never changes the theme) ---
    ThemeColour getBackground() const;   // screen background (warm cream / deep green-black)
    ThemeColour getBackdrop() const;     // window area outside the 480 px column
    ThemeColour getSurface() const;      // cards, bars, text boxes
    ThemeColour getPrimary() const;      // deep green accent: main buttons, active items
    ThemeColour getPrimaryDark() const;  // pressed buttons, strong headings
    ThemeColour getPrimarySoft() const;  // selected chips, hover backgrounds
    ThemeColour getOnPrimary() const;    // text and icons drawn ON a primary-coloured button
    ThemeColour getBorder() const;       // outlines and divider lines
    ThemeColour getTextMain() const;     // normal text
    ThemeColour getTextMuted() const;    // less important text, placeholders
    ThemeColour getDanger() const;       // delete actions, error messages
    ThemeColour getSuccess() const;      // success messages, "Claimed"
    ThemeColour getWarning() const;      // pinned notices
    ThemeColour getOverlay() const;      // see-through layer behind dialogs

    // --- Text sizes (pixels) ---
    static const int FONT_CAPTION = 12;
    static const int FONT_BODY = 15;
    static const int FONT_EMPHASIS = 16;
    static const int FONT_TITLE = 20;
    static const int FONT_HEADING = 26;

    // --- Spacing steps (pixels) ---
    static const int SPACE_XS = 4;
    static const int SPACE_S = 8;
    static const int SPACE_M = 12;
    static const int SPACE_L = 16;
    static const int SPACE_XL = 24;

    // --- Shapes and fixed sizes (pixels) ---
    static const int RADIUS_CARD = 10;          // corner radius of cards and text boxes
    static const int RADIUS_PILL = 18;          // corner radius of pill-shaped buttons
    static const int BUTTON_HEIGHT = 40;
    static const int BUTTON_HEIGHT_SMALL = 32;
    static const int TOP_BAR_HEIGHT = 56;
    static const int BOTTOM_BAR_HEIGHT = 60;
    static const int MIN_CLICK_SIZE = 36;       // smallest comfortable clickable area
    static const int AVATAR_SMALL = 32;
    static const int AVATAR_MEDIUM = 40;
    static const int AVATAR_LARGE = 88;

private:
    // Only this class can create Theme objects (the two palettes below).
    Theme();

    static Theme createLightTheme();
    static Theme createDarkTheme();

    static Theme lightTheme;
    static Theme darkTheme;
    static bool darkModeOn;

    ThemeColour background;
    ThemeColour backdrop;
    ThemeColour surface;
    ThemeColour primary;
    ThemeColour primaryDark;
    ThemeColour primarySoft;
    ThemeColour onPrimary;
    ThemeColour border;
    ThemeColour textMain;
    ThemeColour textMuted;
    ThemeColour danger;
    ThemeColour success;
    ThemeColour warning;
    ThemeColour overlay;
};
