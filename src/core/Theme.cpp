#include "core/Theme.h"

// ---------------------------------------------------------------------------
// Static members: created once when the program starts.
// Light mode is the default (darkModeOn starts as false).
// ---------------------------------------------------------------------------
Theme Theme::lightTheme = Theme::createLightTheme();
Theme Theme::darkTheme = Theme::createDarkTheme();
bool Theme::darkModeOn = false;

Theme::Theme()
{
}

// Campus-inspired light palette: deep green accents on warm cream and white.
Theme Theme::createLightTheme()
{
    Theme theme;
    theme.background  = ThemeColour(0xF6, 0xF1, 0xE4);   // #F6F1E4 warm cream
    theme.backdrop    = ThemeColour(0xE9, 0xE1, 0xCE);   // #E9E1CE darker cream
    theme.surface     = ThemeColour(0xFF, 0xFF, 0xFF);   // #FFFFFF white
    theme.primary     = ThemeColour(0x1E, 0x5B, 0x3E);   // #1E5B3E deep green
    theme.primaryDark = ThemeColour(0x16, 0x3F, 0x2C);   // #163F2C
    theme.primarySoft = ThemeColour(0xE3, 0xEF, 0xE7);   // #E3EFE7 pale green
    theme.onPrimary   = ThemeColour(0xFF, 0xFF, 0xFF);   // white text on green
    theme.border      = ThemeColour(0xE2, 0xDA, 0xC8);   // #E2DAC8
    theme.textMain    = ThemeColour(0x1F, 0x2A, 0x24);   // #1F2A24
    theme.textMuted   = ThemeColour(0x6E, 0x7A, 0x72);   // #6E7A72
    theme.danger      = ThemeColour(0xB8, 0x3A, 0x2E);   // #B83A2E
    theme.success     = ThemeColour(0x2E, 0x7D, 0x4F);   // #2E7D4F
    theme.warning     = ThemeColour(0xC9, 0x8A, 0x1B);   // #C98A1B
    theme.overlay     = ThemeColour(0x00, 0x00, 0x00, 110);
    return theme;
}

// Dark palette: the same green identity, with a lighter green so that it
// stays easy to read on dark surfaces.
Theme Theme::createDarkTheme()
{
    Theme theme;
    theme.background  = ThemeColour(0x12, 0x18, 0x15);   // #121815
    theme.backdrop    = ThemeColour(0x0B, 0x10, 0x0D);   // #0B100D
    theme.surface     = ThemeColour(0x1B, 0x24, 0x20);   // #1B2420
    theme.primary     = ThemeColour(0x5F, 0xB9, 0x8A);   // #5FB98A light green
    theme.primaryDark = ThemeColour(0x8F, 0xD3, 0xAE);   // #8FD3AE
    theme.primarySoft = ThemeColour(0x22, 0x36, 0x2B);   // #22362B
    theme.onPrimary   = ThemeColour(0x0F, 0x1D, 0x16);   // dark text on light green
    theme.border      = ThemeColour(0x2C, 0x3A, 0x33);   // #2C3A33
    theme.textMain    = ThemeColour(0xED, 0xF2, 0xEE);   // #EDF2EE
    theme.textMuted   = ThemeColour(0x9A, 0xA8, 0xA0);   // #9AA8A0
    theme.danger      = ThemeColour(0xE0, 0x67, 0x5A);   // #E0675A
    theme.success     = ThemeColour(0x5F, 0xB9, 0x8A);   // #5FB98A
    theme.warning     = ThemeColour(0xE0, 0xA9, 0x3B);   // #E0A93B
    theme.overlay     = ThemeColour(0x00, 0x00, 0x00, 150);
    return theme;
}

// ---------------------------------------------------------------------------
// Switching
// ---------------------------------------------------------------------------

const Theme& Theme::current()
{
    if (darkModeOn)
    {
        return darkTheme;
    }
    return lightTheme;
}

bool Theme::isDarkMode()
{
    return darkModeOn;
}

void Theme::setDarkMode(bool darkMode)
{
    darkModeOn = darkMode;
}

// ---------------------------------------------------------------------------
// Colour getters
// ---------------------------------------------------------------------------

ThemeColour Theme::getBackground() const  { return background; }
ThemeColour Theme::getBackdrop() const    { return backdrop; }
ThemeColour Theme::getSurface() const     { return surface; }
ThemeColour Theme::getPrimary() const     { return primary; }
ThemeColour Theme::getPrimaryDark() const { return primaryDark; }
ThemeColour Theme::getPrimarySoft() const { return primarySoft; }
ThemeColour Theme::getOnPrimary() const   { return onPrimary; }
ThemeColour Theme::getBorder() const      { return border; }
ThemeColour Theme::getTextMain() const    { return textMain; }
ThemeColour Theme::getTextMuted() const   { return textMuted; }
ThemeColour Theme::getDanger() const      { return danger; }
ThemeColour Theme::getSuccess() const     { return success; }
ThemeColour Theme::getWarning() const     { return warning; }
ThemeColour Theme::getOverlay() const     { return overlay; }
