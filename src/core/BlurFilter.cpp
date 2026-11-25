#include "core/BlurFilter.h"

BlurFilter::BlurFilter(float filterStrength)
    : Filter(filterStrength)
{
}

void BlurFilter::operator()(Picture& picture) const
{
    int radius = 1 + static_cast<int>(strength * 3.0f);
    if (strength <= 0.0f || picture.isEmpty())
    {
        return;
    }

    // Read from an unchanged COPY (deep copy, thanks to the rule of three),
    // so already-blurred pixels do not affect their neighbours.
    Picture original = picture;

    for (int y = 0; y < picture.getHeight(); y++)
    {
        for (int x = 0; x < picture.getWidth(); x++)
        {
            float sums[3] = { 0.0f, 0.0f, 0.0f };
            int count = 0;
            for (int dy = -radius; dy <= radius; dy++)
            {
                for (int dx = -radius; dx <= radius; dx++)
                {
                    int nx = x + dx;
                    int ny = y + dy;
                    if (nx >= 0 && ny >= 0 && nx < picture.getWidth() && ny < picture.getHeight())
                    {
                        for (int c = 0; c < 3; c++)
                        {
                            sums[c] += original.getChannel(nx, ny, c);
                        }
                        count++;
                    }
                }
            }
            for (int c = 0; c < 3; c++)
            {
                picture.setChannel(x, y, c, clampToByte(sums[c] / count));
            }
        }
    }
}

std::string BlurFilter::getName() const
{
    return "Blur";
}
