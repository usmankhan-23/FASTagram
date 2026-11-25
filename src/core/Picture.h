#pragma once

// Picture is a block of pixels in memory (features C2, C3, C4).
// Each pixel is 4 bytes: red, green, blue, alpha (0-255 each), stored row
// by row in one array made with "new[]".
//
// It does NOT use raylib, so it lives in the core layer and can be tested
// on its own. The ImageStore turns files into Pictures and back.
//
// RULE OF THREE (handbook C3): because Picture owns memory (the pixel array),
// it needs all three of these, or two copies would share - and both
// delete - the same array:
//   1. COPY CONSTRUCTOR   Picture b = a;  -> b gets its OWN copy of the pixels
//   2. COPY ASSIGNMENT    b = a;          -> b frees its old pixels, copies a's
//   3. DESTRUCTOR                         -> frees the pixels with delete[]
// This "deep copy" is what lets the crop run on a copy, so the original is
// never damaged and Cancel costs nothing.
class Picture
{
public:
    // An empty picture (0 x 0, no pixels).
    Picture();

    // A picture of the given size, filled with one colour.
    Picture(int width, int height, unsigned char red, unsigned char green,
            unsigned char blue, unsigned char alpha);

    // A picture made from existing RGBA bytes (copied, not taken over).
    Picture(int width, int height, const unsigned char* rgbaBytes);

    Picture(const Picture& other);              // 1. copy constructor
    Picture& operator=(const Picture& other);   // 2. copy assignment
    ~Picture();                                 // 3. destructor

    int getWidth() const;
    int getHeight() const;
    bool isEmpty() const;
    const unsigned char* getBytes() const;

    // Reading and writing one channel of one pixel (channel 0-3 = R, G, B, A).
    unsigned char getChannel(int x, int y, int channel) const;
    void setChannel(int x, int y, int channel, unsigned char value);

    // C3: a square piece of this picture. "zoom" 1.0 = the biggest square
    // that fits; 2.0 = a square half as wide. offsetX/offsetY (-1 .. 1) move
    // the square from the centre towards the edges.
    // Returns a NEW picture; this one is not changed.
    Picture cropSquare(float zoom, float offsetX, float offsetY) const;

    // A smaller copy whose longest side is at most maxSide pixels.
    Picture shrunkTo(int maxSide) const;

private:
    void copyFrom(const Picture& other);   // shared by the copy functions

    int width;
    int height;
    unsigned char* pixels;   // OWNED: width * height * 4 bytes, or nullptr
};
