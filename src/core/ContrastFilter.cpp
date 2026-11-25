#include "core/ContrastFilter.h"

ContrastFilter::ContrastFilter(float filterStrength)
    : Filter(filterStrength)
{
}

void ContrastFilter::operator()(Picture& picture) const
{
    float factor = 1.0f + strength;   // 1 = unchanged, 2 = double contrast
    for (int y = 0; y < picture.getHeight(); y++)
    {
        for (int x = 0; x < picture.getWidth(); x++)
        {
            for (int c = 0; c < 3; c++)
            {
                float value = picture.getChannel(x, y, c);
                picture.setChannel(x, y, c, clampToByte((value - 128.0f) * factor + 128.0f));
            }
        }
    }
}

std::string ContrastFilter::getName() const
{
    return "Contrast";
}
