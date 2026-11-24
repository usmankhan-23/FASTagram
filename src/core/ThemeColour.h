#pragma once

// ThemeColour is our own small colour class: red, green, blue and alpha
// (opacity), each from 0 to 255.
//
// Why not use raylib's Color here? The Core layer must not depend on raylib.
// The UI layer converts a ThemeColour into a raylib Color only at the moment
// it draws something (see Widget::toRaylib()).
class ThemeColour
{
public:
    // Default: opaque black.
    ThemeColour();
    ThemeColour(unsigned char redValue, unsigned char greenValue,
                unsigned char blueValue, unsigned char alphaValue = 255);

    unsigned char getRed() const;
    unsigned char getGreen() const;
    unsigned char getBlue() const;
    unsigned char getAlpha() const;

    // Returns a copy of this colour with a different opacity, for example
    // a see-through version for shadows or the dark layer behind a dialog.
    ThemeColour withAlpha(unsigned char newAlpha) const;

private:
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    unsigned char alpha;
};
