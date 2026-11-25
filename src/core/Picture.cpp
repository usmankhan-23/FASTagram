#include "core/Picture.h"

Picture::Picture()
    : width(0),
      height(0),
      pixels(nullptr)
{
}

Picture::Picture(int pictureWidth, int pictureHeight, unsigned char red, unsigned char green,
                 unsigned char blue, unsigned char alpha)
    : width(pictureWidth),
      height(pictureHeight),
      pixels(nullptr)
{
    if (width <= 0 || height <= 0)
    {
        width = 0;
        height = 0;
        return;
    }
    pixels = new unsigned char[width * height * 4];
    for (int i = 0; i < width * height; i++)
    {
        pixels[i * 4 + 0] = red;
        pixels[i * 4 + 1] = green;
        pixels[i * 4 + 2] = blue;
        pixels[i * 4 + 3] = alpha;
    }
}

Picture::Picture(int pictureWidth, int pictureHeight, const unsigned char* rgbaBytes)
    : width(pictureWidth),
      height(pictureHeight),
      pixels(nullptr)
{
    if (width <= 0 || height <= 0 || rgbaBytes == nullptr)
    {
        width = 0;
        height = 0;
        return;
    }
    pixels = new unsigned char[width * height * 4];
    for (int i = 0; i < width * height * 4; i++)
    {
        pixels[i] = rgbaBytes[i];
    }
}

// 1. Copy constructor: a brand-new object, so there are no old pixels to free.
Picture::Picture(const Picture& other)
    : width(0),
      height(0),
      pixels(nullptr)
{
    copyFrom(other);
}

// 2. Copy assignment: this object may already own pixels.
Picture& Picture::operator=(const Picture& other)
{
    // "a = a;" must not delete the pixels it is about to copy.
    if (this != &other)
    {
        delete[] pixels;     // free our old pixels first
        pixels = nullptr;
        copyFrom(other);
    }
    return *this;            // allows a = b = c;
}

// 3. Destructor: give the memory back.
Picture::~Picture()
{
    delete[] pixels;
}

void Picture::copyFrom(const Picture& other)
{
    width = other.width;
    height = other.height;
    if (other.pixels == nullptr)
    {
        pixels = nullptr;
        return;
    }
    // DEEP copy: new memory of our own, then copy every byte into it.
    pixels = new unsigned char[width * height * 4];
    for (int i = 0; i < width * height * 4; i++)
    {
        pixels[i] = other.pixels[i];
    }
}

int Picture::getWidth() const
{
    return width;
}

int Picture::getHeight() const
{
    return height;
}

bool Picture::isEmpty() const
{
    return pixels == nullptr;
}

const unsigned char* Picture::getBytes() const
{
    return pixels;
}

unsigned char Picture::getChannel(int x, int y, int channel) const
{
    return pixels[(y * width + x) * 4 + channel];
}

void Picture::setChannel(int x, int y, int channel, unsigned char value)
{
    pixels[(y * width + x) * 4 + channel] = value;
}

Picture Picture::cropSquare(float zoom, float offsetX, float offsetY) const
{
    if (isEmpty())
    {
        return Picture();
    }
    if (zoom < 1.0f)
    {
        zoom = 1.0f;
    }

    // Side of the biggest square that fits, made smaller by the zoom.
    int shortSide = width;
    if (height < shortSide)
    {
        shortSide = height;
    }
    int side = static_cast<int>(shortSide / zoom);
    if (side < 1)
    {
        side = 1;
    }

    // Top-left corner: centred, then moved by the offsets (and kept inside).
    int freeX = width - side;
    int freeY = height - side;
    int left = static_cast<int>(freeX / 2.0f + offsetX * freeX / 2.0f);
    int top = static_cast<int>(freeY / 2.0f + offsetY * freeY / 2.0f);
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (left > freeX) left = freeX;
    if (top > freeY) top = freeY;

    Picture result(side, side, 0, 0, 0, 255);
    for (int y = 0; y < side; y++)
    {
        for (int x = 0; x < side; x++)
        {
            for (int c = 0; c < 4; c++)
            {
                result.setChannel(x, y, c, getChannel(left + x, top + y, c));
            }
        }
    }
    return result;
}

Picture Picture::shrunkTo(int maxSide) const
{
    if (isEmpty() || (width <= maxSide && height <= maxSide))
    {
        return *this;   // already small enough: a (deep) copy
    }

    int newWidth = maxSide;
    int newHeight = maxSide;
    if (width > height)
    {
        newHeight = height * maxSide / width;
    }
    else
    {
        newWidth = width * maxSide / height;
    }
    if (newWidth < 1) newWidth = 1;
    if (newHeight < 1) newHeight = 1;

    // "Nearest neighbour": each new pixel takes the closest old pixel.
    Picture result(newWidth, newHeight, 0, 0, 0, 255);
    for (int y = 0; y < newHeight; y++)
    {
        for (int x = 0; x < newWidth; x++)
        {
            int oldX = x * width / newWidth;
            int oldY = y * height / newHeight;
            for (int c = 0; c < 4; c++)
            {
                result.setChannel(x, y, c, getChannel(oldX, oldY, c));
            }
        }
    }
    return result;
}
