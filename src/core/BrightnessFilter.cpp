#include "core/BrightnessFilter.h"

BrightnessFilter::BrightnessFilter(float filterStrength)
    : Filter(filterStrength)
{
}

void BrightnessFilter::operator()(Picture& picture) const
{
    float added = 100.0f * strength;
    for (int y = 0; y < picture.getHeight(); y++)
    {
        for (int x = 0; x < picture.getWidth(); x++)
        {
            for (int c = 0; c < 3; c++)   // red, green, blue (not alpha)
            {
                picture.setChannel(x, y, c, clampToByte(picture.getChannel(x, y, c) + added));
            }
        }
    }
}

std::string BrightnessFilter::getName() const
{
    return "Brightness";
}
