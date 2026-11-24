#include "core/ThemeColour.h"

ThemeColour::ThemeColour()
    : red(0), green(0), blue(0), alpha(255)
{
}

ThemeColour::ThemeColour(unsigned char redValue, unsigned char greenValue,
                         unsigned char blueValue, unsigned char alphaValue)
    : red(redValue), green(greenValue), blue(blueValue), alpha(alphaValue)
{
}

unsigned char ThemeColour::getRed() const
{
    return red;
}

unsigned char ThemeColour::getGreen() const
{
    return green;
}

unsigned char ThemeColour::getBlue() const
{
    return blue;
}

unsigned char ThemeColour::getAlpha() const
{
    return alpha;
}

ThemeColour ThemeColour::withAlpha(unsigned char newAlpha) const
{
    return ThemeColour(red, green, blue, newAlpha);
}
