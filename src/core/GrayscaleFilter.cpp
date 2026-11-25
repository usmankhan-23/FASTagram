#include "core/GrayscaleFilter.h"

GrayscaleFilter::GrayscaleFilter(float filterStrength)
    : Filter(filterStrength)
{
}

void GrayscaleFilter::operator()(Picture& picture) const
{
    for (int y = 0; y < picture.getHeight(); y++)
    {
        for (int x = 0; x < picture.getWidth(); x++)
        {
            float red = picture.getChannel(x, y, 0);
            float green = picture.getChannel(x, y, 1);
            float blue = picture.getChannel(x, y, 2);
            // Human eyes see green as brightest, blue as darkest.
            float grey = 0.30f * red + 0.59f * green + 0.11f * blue;

            // Mix the original colour with grey by the strength.
            picture.setChannel(x, y, 0, clampToByte(red + (grey - red) * strength));
            picture.setChannel(x, y, 1, clampToByte(green + (grey - green) * strength));
            picture.setChannel(x, y, 2, clampToByte(blue + (grey - blue) * strength));
        }
    }
}

std::string GrayscaleFilter::getName() const
{
    return "Grayscale";
}
