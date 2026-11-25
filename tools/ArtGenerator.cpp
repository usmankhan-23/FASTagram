// ArtGenerator - makes FASTagram's original sample artwork.
//
// This small separate program is NOT part of the app. It draws simple
// campus-style scenes and avatars with raylib's image functions (rectangles,
// circles, triangles and gradients - no photos, no outside artwork) and saves
// them as PNG files:
//   resources/images/art/*.png        post pictures (720 x 720)
//   resources/images/avatars/*.png    profile pictures (128 x 128)
// The generated files are committed with the project and listed in
// CREDITS.txt, so the app never needs to run this program.
//
// Build and run it with tools/make_art.bat (from a Visual Studio developer
// command prompt is not needed - the script finds the compiler itself).

#include <string>

#include "raylib.h"

static const int SIZE = 720;

// Draws a triangle twice (both corner orders), because raylib only fills
// triangles whose corners go round in one particular direction.
static void triangle(Image* image, float x1, float y1, float x2, float y2, float x3, float y3, Color colour)
{
    ImageDrawTriangle(image, Vector2{ x1, y1 }, Vector2{ x2, y2 }, Vector2{ x3, y3 }, colour);
    ImageDrawTriangle(image, Vector2{ x1, y1 }, Vector2{ x3, y3 }, Vector2{ x2, y2 }, colour);
}

static void save(Image image, const std::string& path)
{
    ExportImage(image, path.c_str());
    UnloadImage(image);
}

static void makeLibrary(const std::string& folder)
{
    Image image = GenImageGradientLinear(SIZE, SIZE, 0, Color{ 255, 196, 120, 255 }, Color{ 120, 170, 220, 255 });
    ImageDrawRectangle(&image, 0, 560, SIZE, 160, Color{ 70, 110, 70, 255 });          // grass
    ImageDrawRectangle(&image, 110, 250, 500, 320, Color{ 190, 160, 130, 255 });       // building
    triangle(&image, 90, 260, 360, 140, 630, 260, Color{ 150, 90, 70, 255 });          // roof
    for (int i = 0; i < 6; i++)                                                        // columns
    {
        ImageDrawRectangle(&image, 140 + i * 80, 300, 30, 230, Color{ 235, 225, 210, 255 });
    }
    ImageDrawRectangle(&image, 320, 440, 80, 130, Color{ 90, 60, 45, 255 });           // door
    ImageDrawRectangle(&image, 100, 560, 520, 20, Color{ 160, 150, 140, 255 });        // steps
    save(image, folder + "library.png");
}

static void makeCafe(const std::string& folder)
{
    Image image = GenImageGradientLinear(SIZE, SIZE, 0, Color{ 120, 70, 45, 255 }, Color{ 230, 180, 130, 255 });
    ImageDrawRectangle(&image, 0, 420, SIZE, 300, Color{ 150, 95, 60, 255 });          // table
    ImageDrawCircle(&image, 250, 430, 110, Color{ 245, 245, 240, 255 });               // saucer
    ImageDrawCircle(&image, 250, 420, 75, Color{ 255, 255, 255, 255 });                // cup
    ImageDrawCircle(&image, 250, 420, 60, Color{ 110, 60, 30, 255 });                  // chai
    ImageDrawCircle(&image, 250, 415, 30, Color{ 200, 150, 100, 255 });               // foam
    ImageDrawCircle(&image, 500, 470, 70, Color{ 225, 170, 60, 255 });                 // samosa plate
    triangle(&image, 450, 500, 500, 420, 550, 500, Color{ 210, 140, 40, 255 });        // samosa
    for (int i = 0; i < 3; i++)                                                        // steam
    {
        ImageDrawCircle(&image, 220 + i * 30, 300 - i * 40, 14, Color{ 255, 255, 255, 110 });
    }
    save(image, folder + "cafe.png");
}

static void makeSunset(const std::string& folder)
{
    Image image = GenImageGradientLinear(SIZE, SIZE, 0, Color{ 255, 120, 80, 255 }, Color{ 80, 50, 120, 255 });
    ImageDrawCircle(&image, 360, 430, 120, Color{ 255, 220, 120, 255 });               // sun
    triangle(&image, 0, 520, 220, 330, 440, 520, Color{ 60, 50, 90, 255 });            // hills
    triangle(&image, 280, 520, 520, 300, 720, 520, Color{ 70, 60, 105, 255 });
    ImageDrawRectangle(&image, 0, 520, SIZE, 200, Color{ 40, 80, 50, 255 });           // ground
    for (int i = 0; i < 5; i++)                                                        // trees
    {
        int x = 60 + i * 150;
        ImageDrawRectangle(&image, x - 8, 470, 16, 60, Color{ 50, 35, 25, 255 });
        ImageDrawCircle(&image, x, 450, 40, Color{ 30, 70, 40, 255 });
    }
    save(image, folder + "sunset_ground.png");
}

static void makeCodeNight(const std::string& folder)
{
    Image image = GenImageColor(SIZE, SIZE, Color{ 24, 28, 38, 255 });
    ImageDrawRectangle(&image, 60, 60, 600, 470, Color{ 40, 44, 58, 255 });            // screen
    Color colours[4] = { Color{ 120, 200, 140, 255 }, Color{ 230, 170, 90, 255 },
                         Color{ 120, 160, 240, 255 }, Color{ 220, 110, 130, 255 } };
    for (int line = 0; line < 12; line++)                                              // "code"
    {
        int indent = (line % 4) * 30;
        int length = 120 + (line * 53) % 300;
        ImageDrawRectangle(&image, 90 + indent, 90 + line * 35, length, 14, colours[line % 4]);
    }
    ImageDrawRectangle(&image, 300, 530, 120, 60, Color{ 60, 64, 80, 255 });           // stand
    ImageDrawRectangle(&image, 200, 590, 320, 20, Color{ 70, 74, 90, 255 });
    ImageDrawCircle(&image, 620, 640, 40, Color{ 250, 230, 160, 255 });                 // mug
    save(image, folder + "code_night.png");
}

static void makeRobot(const std::string& folder)
{
    Image image = GenImageGradientRadial(SIZE, SIZE, 0.2f, Color{ 200, 230, 240, 255 }, Color{ 60, 110, 150, 255 });
    ImageDrawRectangle(&image, 250, 300, 220, 220, Color{ 180, 185, 195, 255 });       // body
    ImageDrawRectangle(&image, 270, 150, 180, 140, Color{ 200, 205, 215, 255 });       // head
    ImageDrawCircle(&image, 320, 215, 22, Color{ 40, 200, 220, 255 });                 // eyes
    ImageDrawCircle(&image, 400, 215, 22, Color{ 40, 200, 220, 255 });
    ImageDrawRectangle(&image, 355, 110, 10, 40, Color{ 120, 120, 130, 255 });         // antenna
    ImageDrawCircle(&image, 360, 105, 14, Color{ 240, 80, 80, 255 });
    ImageDrawRectangle(&image, 190, 320, 60, 150, Color{ 160, 165, 175, 255 });        // arms
    ImageDrawRectangle(&image, 470, 320, 60, 150, Color{ 160, 165, 175, 255 });
    ImageDrawRectangle(&image, 270, 520, 60, 110, Color{ 140, 145, 155, 255 });        // legs
    ImageDrawRectangle(&image, 390, 520, 60, 110, Color{ 140, 145, 155, 255 });
    ImageDrawCircle(&image, 360, 410, 40, Color{ 250, 190, 60, 255 });                 // chest light
    save(image, folder + "robotics.png");
}

static void makeNotes(const std::string& folder)
{
    Image image = GenImageColor(SIZE, SIZE, Color{ 215, 200, 170, 255 });
    ImageDrawRectangle(&image, 110, 80, 500, 560, Color{ 252, 250, 240, 255 });        // page
    for (int line = 0; line < 13; line++)                                              // ruled lines
    {
        ImageDrawRectangle(&image, 130, 140 + line * 38, 460, 3, Color{ 150, 190, 230, 255 });
    }
    ImageDrawRectangle(&image, 180, 80, 4, 560, Color{ 230, 120, 120, 255 });          // margin
    for (int line = 0; line < 8; line++)                                               // "writing"
    {
        ImageDrawRectangle(&image, 200, 120 + line * 38, 150 + (line * 71) % 220, 8, Color{ 60, 70, 110, 255 });
    }
    ImageDrawLineEx(&image, Vector2{ 480, 600 }, Vector2{ 650, 400 }, 24, Color{ 240, 190, 50, 255 });   // pencil
    save(image, folder + "study_notes.png");
}

static void makeCricket(const std::string& folder)
{
    Image image = GenImageGradientLinear(SIZE, SIZE, 0, Color{ 150, 200, 240, 255 }, Color{ 90, 170, 90, 255 });
    ImageDrawRectangle(&image, 0, 300, SIZE, 420, Color{ 80, 160, 80, 255 });          // field
    ImageDrawRectangle(&image, 290, 300, 140, 420, Color{ 200, 180, 130, 255 });       // pitch
    for (int i = 0; i < 3; i++)                                                        // stumps
    {
        ImageDrawRectangle(&image, 335 + i * 22, 330, 8, 90, Color{ 245, 240, 225, 255 });
    }
    ImageDrawCircle(&image, 480, 250, 18, Color{ 200, 30, 40, 255 });                  // ball
    ImageDrawCircle(&image, 600, 110, 50, Color{ 255, 240, 170, 255 });                // sun
    save(image, folder + "cricket.png");
}

static void makeGate(const std::string& folder)
{
    Image image = GenImageGradientLinear(SIZE, SIZE, 0, Color{ 170, 210, 235, 255 }, Color{ 240, 240, 230, 255 });
    ImageDrawRectangle(&image, 0, 560, SIZE, 160, Color{ 120, 120, 125, 255 });        // road
    ImageDrawRectangle(&image, 120, 220, 90, 340, Color{ 40, 90, 70, 255 });           // pillars
    ImageDrawRectangle(&image, 510, 220, 90, 340, Color{ 40, 90, 70, 255 });
    ImageDrawRectangle(&image, 100, 180, 520, 80, Color{ 30, 75, 60, 255 });           // top beam
    ImageDrawRectangle(&image, 300, 200, 120, 40, Color{ 240, 240, 240, 255 });        // sign
    ImageDrawCircle(&image, 160, 600, 60, Color{ 60, 130, 70, 255 });                  // bushes
    ImageDrawCircle(&image, 560, 600, 60, Color{ 60, 130, 70, 255 });
    save(image, folder + "campus_gate.png");
}

static void makeAvatar(const std::string& folder, int number, Color background, Color skin, Color shirt)
{
    Image image = GenImageColor(128, 128, background);
    ImageDrawCircle(&image, 64, 140, 52, shirt);   // shoulders
    ImageDrawCircle(&image, 64, 54, 28, skin);      // head
    save(image, folder + "avatar_" + std::to_string(number) + ".png");
}

int main()
{
    std::string art = "../resources/images/art/";
    std::string avatars = "../resources/images/avatars/";

    makeLibrary(art);
    makeCafe(art);
    makeSunset(art);
    makeCodeNight(art);
    makeRobot(art);
    makeNotes(art);
    makeCricket(art);
    makeGate(art);

    makeAvatar(avatars, 1, Color{ 120, 170, 140, 255 }, Color{ 230, 190, 150, 255 }, Color{ 40, 80, 70, 255 });
    makeAvatar(avatars, 2, Color{ 240, 190, 120, 255 }, Color{ 200, 150, 110, 255 }, Color{ 160, 60, 70, 255 });
    makeAvatar(avatars, 3, Color{ 150, 170, 220, 255 }, Color{ 170, 120, 90, 255 }, Color{ 50, 60, 110, 255 });
    makeAvatar(avatars, 4, Color{ 220, 150, 170, 255 }, Color{ 235, 200, 170, 255 }, Color{ 90, 50, 90, 255 });
    makeAvatar(avatars, 5, Color{ 200, 210, 140, 255 }, Color{ 190, 140, 100, 255 }, Color{ 70, 100, 40, 255 });
    makeAvatar(avatars, 6, Color{ 170, 210, 220, 255 }, Color{ 220, 180, 140, 255 }, Color{ 30, 100, 120, 255 });
    return 0;
}
