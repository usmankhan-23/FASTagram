#include "core/Filter.h"

Filter::Filter(float filterStrength)
    : strength(filterStrength)
{
    if (strength < 0.0f)
    {
        strength = 0.0f;
    }
    if (strength > 1.0f)
    {
        strength = 1.0f;
    }
}

Filter::~Filter()
{
}

float Filter::getStrength() const
{
    return strength;
}

unsigned char Filter::clampToByte(float value)
{
    if (value < 0.0f)
    {
        return 0;
    }
    if (value > 255.0f)
    {
        return 255;
    }
    return static_cast<unsigned char>(value);
}
