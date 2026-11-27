#pragma once

#include "core/ThemeColour.h"

// Theme holds FASTagram's design system: the colours of the current theme
// (light or dark) and the fixed sizes used by every screen and widget.
//
// Design direction: calm and mostly black / white / grey. Colour is kept for
// MEANING only: pink for likes, badges and danger, blue for links, and one
// accent colour that matches the app mark.
//
// Feature T1 (light and dark theme):
// - There are exactly two palettes: lightTheme and darkTheme. They are
//   STATIC MEMBERS - they belong to the class, not to any object, so the
//   whole program shares them without a global variable.
// - Theme::current() returns the colours to draw with. Widgets and screens
//   ask for them EVERY time they draw and never keep their own copy.
//
// CROSSFADE: when the theme is switched, isDarkMode() changes at once (so
// the setting is saved exactly as before), and current() starts blending
// from the old colours to the new ones over about 0.2 seconds. The blended
// colours live in a third static Theme, "shownTheme". The UI moves the
// blend on once per frame with advanceFade(seconds). The Theme itself never
// asks for the time, so the Core layer still does not need raylib.
//
// Dark mode is the default.
class Theme
{
public:
    // --- Switching the theme (static: called as Theme::setDarkMode(true)) ---
    static const Theme& current();
    static bool isDarkMode();
    static void setDarkMode(bool darkMode);

    // Moves the crossfade on by "seconds" (called once per frame by the UI).
    static void advanceFade(float seconds);

    // --- Colours (const: reading a colour never changes the theme) ---
    ThemeColour getBackground() const;   // screen background (black / white)
    ThemeColour getBackdrop() const;     // window area outside the 480 px column
    ThemeColour getSurface() const;      // cards, bars, text boxes
    ThemeColour getElevated() const;     // menus, dialogs, toasts (one step above a surface)
    ThemeColour getPrimary() const;      // main buttons and active items (white on dark, black on light)
    ThemeColour getPrimaryDark() const;  // pressed main buttons
    ThemeColour getPrimarySoft() const;  // selected chips, hover backgrounds
    ThemeColour getOnPrimary() const;    // text and icons drawn ON a primary button
    ThemeColour getBorder() const;       // outlines of text boxes and outline buttons
    ThemeColour getHairline() const;     // thin divider lines and card edges
    ThemeColour getThreadLine() const;   // connector lines (e.g. reply threads)
    ThemeColour getTextMain() const;     // normal text
    ThemeColour getTextMuted() const;    // less important text, placeholders, times
    ThemeColour getTextFaint() const;    // very quiet text and disabled items
    ThemeColour getLike() const;         // liked heart, unread badge
    ThemeColour getLink() const;         // #tags, @mentions, links
    ThemeColour getAccent() const;       // brand accent (the mark's orange), small highlights
    // The three parts of the FASTagram mark (brighter on dark, deeper on light).
    ThemeColour getMarkStem() const;     // orange: the F's stem
    ThemeColour getMarkTop() const;      // pink: the top bar
    ThemeColour getMarkMiddle() const;   // yellow: the middle bar
    ThemeColour getDanger() const;       // delete actions, error messages
    ThemeColour getSuccess() const;      // success messages, "Claimed"
    ThemeColour getWarning() const;      // pinned notices
    ThemeColour getOverlay() const;      // see-through layer behind dialogs

    // --- Text sizes (pixels) ---
    static const int FONT_FINE = 12;      // fine print
    static const int FONT_CAPTION = 12;   // small labels (kept for existing code)
    static const int FONT_META = 13;      // times and metadata
    static const int FONT_BODY = 15;      // body text and usernames
    static const int FONT_EMPHASIS = 16;
    static const int FONT_TITLE = 20;     // screen titles (Inter Bold)
    static const int FONT_HEADING = 26;

    // --- Spacing steps (pixels, mostly on an 8 px grid) ---
    static const int SPACE_XS = 4;
    static const int SPACE_S = 8;
    static const int SPACE_M = 12;
    static const int SPACE_L = 16;
    static const int SPACE_XL = 24;
    static const int SPACE_XXL = 32;

    // --- Shapes and fixed sizes (pixels) ---
    static const int RADIUS_CARD = 16;          // corner radius of cards
    static const int RADIUS_FIELD = 12;         // corner radius of text boxes
    static const int RADIUS_PILL = 100;         // big enough to make any button a full pill
    static const int BUTTON_HEIGHT = 40;
    static const int BUTTON_HEIGHT_SMALL = 32;
    static const int TOP_BAR_HEIGHT = 56;
    static const int BOTTOM_BAR_HEIGHT = 60;
    static const int MIN_CLICK_SIZE = 36;       // smallest comfortable clickable area
    static const int AVATAR_SMALL = 32;
    static const int AVATAR_MEDIUM = 40;
    static const int AVATAR_LARGE = 88;

    // --- Motion (seconds) ---
    static constexpr float THEME_FADE_SECONDS = 0.2f;

private:
    // Only this class can create Theme objects (the palettes below).
    Theme();

    static Theme createLightTheme();
    static Theme createDarkTheme();
    static const Theme& targetTheme();   // darkTheme or lightTheme, whichever is switched on

    // A palette part-way between two others (amount 0 = from, 1 = to).
    static Theme mix(const Theme& from, const Theme& to, float amount);
    static ThemeColour mixColour(const ThemeColour& from, const ThemeColour& to, float amount);

    static Theme lightTheme;
    static Theme darkTheme;
    static Theme shownTheme;      // what current() returns (blended during a fade)
    static Theme fadeStart;       // the colours shown when the fade started
    static float fadeProgress;    // 0 = just switched, 1 = finished
    static bool darkModeOn;
    static bool fadingAllowed;    // false until the first frame: a theme set at startup appears at once

    ThemeColour background;
    ThemeColour backdrop;
    ThemeColour surface;
    ThemeColour elevated;
    ThemeColour primary;
    ThemeColour primaryDark;
    ThemeColour primarySoft;
    ThemeColour onPrimary;
    ThemeColour border;
    ThemeColour hairline;
    ThemeColour threadLine;
    ThemeColour textMain;
    ThemeColour textMuted;
    ThemeColour textFaint;
    ThemeColour like;
    ThemeColour link;
    ThemeColour accent;
    ThemeColour markStem;
    ThemeColour markTop;
    ThemeColour markMiddle;
    ThemeColour danger;
    ThemeColour success;
    ThemeColour warning;
    ThemeColour overlay;
};
