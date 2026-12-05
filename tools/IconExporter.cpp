// IconExporter - makes FASTagram's icon files from the app mark.
//
// This small separate program is NOT part of the app. It draws the mark with
// the app's own AppMark class (so the files always match what the app
// draws) and saves:
//   ../resources/images/app_icon.png       256 x 256 app icon (mark on a dark rounded tile)
//   ../resources/images/app_mark_mono.png  256 x 256 white mark on transparent
//   build/FASTagram.ico                    16, 32, 48 and 256 px icon for the .exe
//   build/logo_preview.png                 preview sheet for checking the sizes
// The .ico is only written into tools/build; copying it over src/icon.ico is
// a separate, deliberate step.
//
// Every picture is drawn large (1024 px) into a render texture and then
// scaled down, which gives smooth edges at every size.
//
// Build and run it with tools/make_icons.bat (build FASTGram Debug x64 first,
// so bin/Debug/raylib.lib exists).

#include <cstdint>
#include <fstream>
#include <string>
#include "core/DynamicArray.h"

#include "raylib.h"
#include "core/Theme.h"
#include "ui/widgets/AppMark.h"
#include "ui/widgets/Widget.h"

static const int BIG = 1024;
static const Color TILE_COLOUR = { 0x06, 0x07, 0x0D, 255 };   // the design's dark background
static const float TILE_ROUNDNESS = 0.44f;                    // corner radius = 22% of the tile
static const float MARK_ON_TILE = 0.80f;                      // mark size as a share of the tile

enum Style { COLOUR_ON_DARK, COLOUR_ON_LIGHT, TILE, MONO_WHITE, MONO_INK };

// Draws one version of the mark at 1024 x 1024 on a transparent background
// and returns it as an image.
static Image renderBig(Style style)
{
    RenderTexture2D target = LoadRenderTexture(BIG, BIG);
    BeginTextureMode(target);
    ClearBackground(BLANK);
    Vector2 centre = { BIG / 2.0f, BIG / 2.0f };

    if (style == TILE)
    {
        DrawRectangleRounded({ 0.0f, 0.0f, (float)BIG, (float)BIG }, TILE_ROUNDNESS, 48, TILE_COLOUR);
        Theme::setDarkMode(true);
        const Theme& theme = Theme::current();
        AppMark::drawWithColours(centre, BIG * MARK_ON_TILE, Widget::toRaylib(theme.getMarkStem()),
                                 Widget::toRaylib(theme.getMarkTop()), Widget::toRaylib(theme.getMarkMiddle()));
    }
    else if (style == COLOUR_ON_DARK || style == COLOUR_ON_LIGHT)
    {
        bool dark = (style == COLOUR_ON_DARK);
        Theme::setDarkMode(dark);
        const Theme& theme = Theme::current();
        AppMark::drawWithColours(centre, (float)BIG, Widget::toRaylib(theme.getMarkStem()),
                                 Widget::toRaylib(theme.getMarkTop()), Widget::toRaylib(theme.getMarkMiddle()));
    }
    else if (style == MONO_WHITE)
    {
        AppMark::drawMono(centre, (float)BIG, WHITE);
    }
    else
    {
        AppMark::drawMono(centre, (float)BIG, Color{ 0x0A, 0x0A, 0x0A, 255 });
    }

    EndTextureMode();
    Image image = LoadImageFromTexture(target.texture);
    ImageFlipVertical(&image);   // render textures are stored upside down
    UnloadRenderTexture(target);
    return image;
}

static Image scaled(const Image& big, int size)
{
    Image copy = ImageCopy(big);
    ImageResize(&copy, size, size);
    return copy;
}

// Writes an .ico file whose entries are PNG pictures (supported since Windows Vista).
// ICO layout: a 6-byte header, one 16-byte entry per picture, then the pictures.
static bool writeIco(const std::string& path, const DynamicArray<Image>& pictures)
{
    DynamicArray<std::string> pngs;   // each entry holds one PNG file's bytes
    for (std::size_t i = 0; i < pictures.size(); i++)
    {
        int byteCount = 0;
        unsigned char* data = ExportImageToMemory(pictures[i], ".png", &byteCount);
        if (data == nullptr)
        {
            return false;
        }
        pngs.push_back(std::string(reinterpret_cast<const char*>(data), static_cast<std::size_t>(byteCount)));
        MemFree(data);
    }

    std::ofstream out(path, std::ios::binary);
    if (!out)
    {
        return false;
    }
    std::uint16_t header[3] = { 0, 1, static_cast<std::uint16_t>(pictures.size()) };   // reserved, type 1 = icon, count
    out.write(reinterpret_cast<const char*>(header), sizeof(header));

    std::uint32_t offset = 6 + 16 * static_cast<std::uint32_t>(pictures.size());
    for (std::size_t i = 0; i < pictures.size(); i++)
    {
        int size = pictures[i].width;
        unsigned char sizeByte = 0;   // 0 means 256
        if (size < 256)
        {
            sizeByte = static_cast<unsigned char>(size);
        }
        unsigned char entryStart[4] = { sizeByte, sizeByte, 0, 0 };   // width, height, colours, reserved
        std::uint16_t planes = 1;
        std::uint16_t bitsPerPixel = 32;
        std::uint32_t byteCount = static_cast<std::uint32_t>(pngs[i].size());
        out.write(reinterpret_cast<const char*>(entryStart), 4);
        out.write(reinterpret_cast<const char*>(&planes), 2);
        out.write(reinterpret_cast<const char*>(&bitsPerPixel), 2);
        out.write(reinterpret_cast<const char*>(&byteCount), 4);
        out.write(reinterpret_cast<const char*>(&offset), 4);
        offset += byteCount;
    }
    for (std::size_t i = 0; i < pngs.size(); i++)
    {
        out.write(pngs[i].data(), static_cast<std::streamsize>(pngs[i].size()));
    }
    return static_cast<bool>(out);
}

// One row of the preview sheet: the picture at 256, 64, 32 and 20 px on a background.
static void previewRow(Image* sheet, const Image& big, int x, int y, Color background, const char* label, Color labelColour)
{
    ImageDrawRectangle(sheet, x, y, 520, 290, background);
    int sizes[4] = { 256, 64, 32, 20 };
    int xs[4] = { x + 14, x + 300, x + 390, x + 448 };
    int ys[4] = { y + 18, y + 40, y + 56, y + 62 };
    for (int i = 0; i < 4; i++)
    {
        Image small = scaled(big, sizes[i]);
        ImageDrawImage(sheet, small, xs[i], ys[i], WHITE);
        UnloadImage(small);
    }
    ImageDrawText(sheet, "64          32       20", x + 310, y + 112, 10, labelColour);
    ImageDrawText(sheet, label, x + 300, y + 262, 10, labelColour);
}

int main()
{
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(64, 64, "IconExporter");

    Image tile = renderBig(TILE);
    Image onDark = renderBig(COLOUR_ON_DARK);
    Image onLight = renderBig(COLOUR_ON_LIGHT);
    Image monoWhite = renderBig(MONO_WHITE);
    Image monoInk = renderBig(MONO_INK);

    // 1. The two PNG files used by the app.
    Image appIcon = scaled(tile, 256);
    ExportImage(appIcon, "../resources/images/app_icon.png");
    UnloadImage(appIcon);
    Image mono = scaled(monoWhite, 256);
    ExportImage(mono, "../resources/images/app_mark_mono.png");
    UnloadImage(mono);

    // 2. The .ico for the executable (staged in tools/build only).
    DynamicArray<Image> icoPictures;
    int icoSizes[4] = { 16, 32, 48, 256 };
    for (int i = 0; i < 4; i++)
    {
        icoPictures.push_back(scaled(tile, icoSizes[i]));
    }
    bool icoWritten = writeIco("build/FASTagram.ico", icoPictures);
    for (std::size_t i = 0; i < icoPictures.size(); i++)
    {
        UnloadImage(icoPictures[i]);
    }

    // 3. Preview sheet.
    Color black = { 0, 0, 0, 255 };
    Color white = { 255, 255, 255, 255 };
    Color grey = { 150, 150, 150, 255 };
    Color darkGrey = { 90, 90, 90, 255 };
    Image sheet = GenImageColor(1070, 50 + 300 * 3 + 10, Color{ 70, 70, 70, 255 });
    ImageDrawText(&sheet, "FASTagram mark (Composition) - 256 / 64 / 32 / 20 px", 12, 14, 20, WHITE);
    previewRow(&sheet, onDark, 10, 50, black, "Standalone mark - on dark", grey);
    previewRow(&sheet, onLight, 540, 50, white, "Standalone mark - on light", darkGrey);
    previewRow(&sheet, tile, 10, 350, black, "App icon tile - on dark", grey);
    previewRow(&sheet, tile, 540, 350, white, "App icon tile - on light", darkGrey);
    previewRow(&sheet, monoWhite, 10, 650, black, "Monochrome - white", grey);
    previewRow(&sheet, monoInk, 540, 650, white, "Monochrome - near-black", darkGrey);
    ExportImage(sheet, "build/logo_preview.png");
    UnloadImage(sheet);

    UnloadImage(tile);
    UnloadImage(onDark);
    UnloadImage(onLight);
    UnloadImage(monoWhite);
    UnloadImage(monoInk);
    CloseWindow();

    if (!icoWritten)
    {
        TraceLog(LOG_ERROR, "Could not write build/FASTagram.ico");
        return 1;
    }
    return 0;
}
