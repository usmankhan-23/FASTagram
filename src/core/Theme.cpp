#include "core/Theme.h"

// The colours that are the same in both themes.
// They are defined BEFORE the palettes below, because C++ creates static
// objects in one file from top to bottom and the palettes use these.
static const ThemeColour LIKE_PINK(0xFE, 0x01, 0x69);     // #FE0169
static const ThemeColour LINK_BLUE(0x1D, 0xA1, 0xF2);     // #1DA1F2

// ---------------------------------------------------------------------------
// Static members: created once when the program starts.
// Dark mode is the default (darkModeOn starts as true).
// ---------------------------------------------------------------------------
Theme Theme::lightTheme = Theme::createLightTheme();
Theme Theme::darkTheme = Theme::createDarkTheme();
Theme Theme::shownTheme = Theme::createDarkTheme();
Theme Theme::fadeStart = Theme::createDarkTheme();
float Theme::fadeProgress = 1.0f;
bool Theme::darkModeOn = true;
bool Theme::fadingAllowed = false;

Theme::Theme()
{
}

// Dark: pure black background with white text. Muted, faint and line
// colours are WHITE made see-through, so they look right on any dark surface.
Theme Theme::createDarkTheme()
{
    Theme theme;
    theme.background  = ThemeColour(0x00, 0x00, 0x00);         // #000000
    theme.backdrop    = ThemeColour(0x0A, 0x0A, 0x0A);         // just off black, outside the column
    theme.surface     = ThemeColour(0x18, 0x18, 0x18);         // #181818
    theme.elevated    = ThemeColour(0x25, 0x25, 0x25);         // #252525
    theme.primary     = ThemeColour(0xFF, 0xFF, 0xFF);         // white pill buttons
    theme.primaryDark = ThemeColour(0xD6, 0xD6, 0xD6);         // pressed
    theme.primarySoft = ThemeColour(0x25, 0x25, 0x25);         // selected chip / hover
    theme.onPrimary   = ThemeColour(0x00, 0x00, 0x00);         // black text on white
    theme.border      = ThemeColour(0xFF, 0xFF, 0xFF, 64);     // 25% white: outlines you can see
    theme.hairline    = ThemeColour(0xFF, 0xFF, 0xFF, 38);     // 15% white
    theme.threadLine  = ThemeColour(0xFF, 0xFF, 0xFF, 51);     // 20% white
    theme.textMain    = ThemeColour(0xFF, 0xFF, 0xFF);         // #FFFFFF
    theme.textMuted   = ThemeColour(0xFF, 0xFF, 0xFF, 128);    // 50% white
    theme.textFaint   = ThemeColour(0xFF, 0xFF, 0xFF, 77);     // 30% white
    theme.like        = LIKE_PINK;
    theme.link        = LINK_BLUE;
    theme.accent      = ThemeColour(0xFF, 0x8A, 0x3D);         // the mark's orange
    theme.markStem    = ThemeColour(0xFF, 0x8A, 0x3D);         // #FF8A3D orange
    theme.markTop     = ThemeColour(0xFF, 0x4F, 0x9A);         // #FF4F9A pink
    theme.markMiddle  = ThemeColour(0xFF, 0xD2, 0x3F);         // #FFD23F yellow
    theme.danger      = LIKE_PINK;
    theme.success     = ThemeColour(0x3D, 0xD6, 0x8C);         // #3DD68C
    theme.warning     = ThemeColour(0xF5, 0xB0, 0x41);         // #F5B041
    theme.overlay     = ThemeColour(0x00, 0x00, 0x00, 170);
    return theme;
}

// Light: white background, #F5F5F5 surfaces, near-black text. The see-through
// colours are near-black instead of white.
Theme Theme::createLightTheme()
{
    Theme theme;
    theme.background  = ThemeColour(0xFF, 0xFF, 0xFF);         // #FFFFFF
    theme.backdrop    = ThemeColour(0xEF, 0xEF, 0xEF);         // light grey outside the column
    theme.surface     = ThemeColour(0xF5, 0xF5, 0xF5);         // #F5F5F5
    theme.elevated    = ThemeColour(0xFF, 0xFF, 0xFF);         // white menus with a shadow
    theme.primary     = ThemeColour(0x0A, 0x0A, 0x0A);         // black pill buttons
    theme.primaryDark = ThemeColour(0x33, 0x33, 0x33);         // pressed
    theme.primarySoft = ThemeColour(0xEB, 0xEB, 0xEB);         // selected chip / hover
    theme.onPrimary   = ThemeColour(0xFF, 0xFF, 0xFF);         // white text on black
    theme.border      = ThemeColour(0x0A, 0x0A, 0x0A, 56);     // 22% near-black
    theme.hairline    = ThemeColour(0x0A, 0x0A, 0x0A, 31);     // 12% near-black
    theme.threadLine  = ThemeColour(0x0A, 0x0A, 0x0A, 46);     // 18% near-black
    theme.textMain    = ThemeColour(0x0A, 0x0A, 0x0A);         // #0A0A0A
    theme.textMuted   = ThemeColour(0x0A, 0x0A, 0x0A, 140);    // 55% (a little stronger on white for contrast)
    theme.textFaint   = ThemeColour(0x0A, 0x0A, 0x0A, 82);     // 32%
    theme.like        = LIKE_PINK;
    theme.link        = ThemeColour(0x0C, 0x8B, 0xD9);         // slightly deeper blue, readable on white
    theme.accent      = ThemeColour(0xE0, 0x66, 0x1C);         // the mark's deeper orange
    theme.markStem    = ThemeColour(0xE0, 0x66, 0x1C);         // #E0661C orange
    theme.markTop     = ThemeColour(0xE0, 0x33, 0x7F);         // #E0337F pink
    theme.markMiddle  = ThemeColour(0xE0, 0xAE, 0x00);         // #E0AE00 yellow
    theme.danger      = LIKE_PINK;
    theme.success     = ThemeColour(0x1A, 0x9E, 0x5C);         // #1A9E5C
    theme.warning     = ThemeColour(0xC9, 0x7E, 0x0A);         // #C97E0A
    theme.overlay     = ThemeColour(0x00, 0x00, 0x00, 110);
    return theme;
}

// ---------------------------------------------------------------------------
// Switching and the crossfade
// ---------------------------------------------------------------------------

// The palette that the current mode is heading for.
const Theme& Theme::targetTheme()
{
    if (darkModeOn)
    {
        return darkTheme;
    }
    return lightTheme;
}

const Theme& Theme::current()
{
    return shownTheme;
}

bool Theme::isDarkMode()
{
    return darkModeOn;
}

void Theme::setDarkMode(bool darkMode)
{
    if (darkMode == darkModeOn && fadeProgress >= 1.0f)
    {
        return;   // nothing changes
    }
    darkModeOn = darkMode;

    const Theme& target = targetTheme();
    if (!fadingAllowed)
    {
        // Before the first frame (loading config.txt): no fade, just switch.
        shownTheme = target;
        fadeProgress = 1.0f;
        return;
    }

    // Start blending from whatever is on screen now (this also works if the
    // user switches again in the middle of a fade).
    fadeStart = shownTheme;
    fadeProgress = 0.0f;
}

void Theme::advanceFade(float seconds)
{
    fadingAllowed = true;
    if (fadeProgress >= 1.0f)
    {
        return;
    }

    fadeProgress += seconds / THEME_FADE_SECONDS;
    if (fadeProgress > 1.0f)
    {
        fadeProgress = 1.0f;
    }

    // Ease out (fast first, gentle at the end): 1 - (1 - p)^3.
    float remaining = 1.0f - fadeProgress;
    float eased = 1.0f - remaining * remaining * remaining;

    const Theme& target = targetTheme();
    shownTheme = mix(fadeStart, target, eased);
}

ThemeColour Theme::mixColour(const ThemeColour& from, const ThemeColour& to, float amount)
{
    // Each channel moves "amount" of the way from one value to the other.
    float red = from.getRed() + (to.getRed() - from.getRed()) * amount;
    float green = from.getGreen() + (to.getGreen() - from.getGreen()) * amount;
    float blue = from.getBlue() + (to.getBlue() - from.getBlue()) * amount;
    float alpha = from.getAlpha() + (to.getAlpha() - from.getAlpha()) * amount;
    return ThemeColour(static_cast<unsigned char>(red + 0.5f), static_cast<unsigned char>(green + 0.5f),
                       static_cast<unsigned char>(blue + 0.5f), static_cast<unsigned char>(alpha + 0.5f));
}

Theme Theme::mix(const Theme& from, const Theme& to, float amount)
{
    Theme result;
    result.background  = mixColour(from.background, to.background, amount);
    result.backdrop    = mixColour(from.backdrop, to.backdrop, amount);
    result.surface     = mixColour(from.surface, to.surface, amount);
    result.elevated    = mixColour(from.elevated, to.elevated, amount);
    result.primary     = mixColour(from.primary, to.primary, amount);
    result.primaryDark = mixColour(from.primaryDark, to.primaryDark, amount);
    result.primarySoft = mixColour(from.primarySoft, to.primarySoft, amount);
    result.onPrimary   = mixColour(from.onPrimary, to.onPrimary, amount);
    result.border      = mixColour(from.border, to.border, amount);
    result.hairline    = mixColour(from.hairline, to.hairline, amount);
    result.threadLine  = mixColour(from.threadLine, to.threadLine, amount);
    result.textMain    = mixColour(from.textMain, to.textMain, amount);
    result.textMuted   = mixColour(from.textMuted, to.textMuted, amount);
    result.textFaint   = mixColour(from.textFaint, to.textFaint, amount);
    result.like        = mixColour(from.like, to.like, amount);
    result.link        = mixColour(from.link, to.link, amount);
    result.accent      = mixColour(from.accent, to.accent, amount);
    result.markStem    = mixColour(from.markStem, to.markStem, amount);
    result.markTop     = mixColour(from.markTop, to.markTop, amount);
    result.markMiddle  = mixColour(from.markMiddle, to.markMiddle, amount);
    result.danger      = mixColour(from.danger, to.danger, amount);
    result.success     = mixColour(from.success, to.success, amount);
    result.warning     = mixColour(from.warning, to.warning, amount);
    result.overlay     = mixColour(from.overlay, to.overlay, amount);
    return result;
}

// ---------------------------------------------------------------------------
// Colour getters
// ---------------------------------------------------------------------------

ThemeColour Theme::getBackground() const  { return background; }
ThemeColour Theme::getBackdrop() const    { return backdrop; }
ThemeColour Theme::getSurface() const     { return surface; }
ThemeColour Theme::getElevated() const    { return elevated; }
ThemeColour Theme::getPrimary() const     { return primary; }
ThemeColour Theme::getPrimaryDark() const { return primaryDark; }
ThemeColour Theme::getPrimarySoft() const { return primarySoft; }
ThemeColour Theme::getOnPrimary() const   { return onPrimary; }
ThemeColour Theme::getBorder() const      { return border; }
ThemeColour Theme::getHairline() const    { return hairline; }
ThemeColour Theme::getThreadLine() const  { return threadLine; }
ThemeColour Theme::getTextMain() const    { return textMain; }
ThemeColour Theme::getTextMuted() const   { return textMuted; }
ThemeColour Theme::getTextFaint() const   { return textFaint; }
ThemeColour Theme::getLike() const        { return like; }
ThemeColour Theme::getLink() const        { return link; }
ThemeColour Theme::getAccent() const      { return accent; }
ThemeColour Theme::getMarkStem() const    { return markStem; }
ThemeColour Theme::getMarkTop() const     { return markTop; }
ThemeColour Theme::getMarkMiddle() const  { return markMiddle; }
ThemeColour Theme::getDanger() const      { return danger; }
ThemeColour Theme::getSuccess() const     { return success; }
ThemeColour Theme::getWarning() const     { return warning; }
ThemeColour Theme::getOverlay() const     { return overlay; }
