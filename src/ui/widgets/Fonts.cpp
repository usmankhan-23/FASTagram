#include "ui/widgets/Fonts.h"

#include <iostream>

Font Fonts::regularFont;
Font Fonts::boldFont;
Font Fonts::titleFont;
bool Fonts::interLoaded = false;
bool Fonts::boldLoaded = false;
bool Fonts::titleLoaded = false;

// Loads one Inter file. Returns true and fills "font" if it worked.
// "static" here (outside a class) means this helper is only visible in this file.
static bool loadInterFile(const char* path, int loadSize, Font& font)
{
    if (!FileExists(path))
    {
        return false;
    }

    // The characters we need: normal keyboard characters (32 to 126) plus
    // a middle dot, a bullet and an ellipsis for nicer labels.
    DynamicArray<int> characters;
    for (int code = 32; code <= 126; code++)
    {
        characters.push_back(code);
    }
    characters.push_back(0x00B7);   // middle dot
    characters.push_back(0x2022);   // bullet
    characters.push_back(0x2026);   // ellipsis

    font = LoadFontEx(path, loadSize, characters.data(), static_cast<int>(characters.size()));
    if (!IsFontValid(font) || font.texture.id == 0)
    {
        return false;
    }

    // Mipmaps + trilinear filtering keep the large font smooth when it is
    // drawn at small sizes such as 12 or 15 pixels.
    GenTextureMipmaps(&font.texture);
    SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
    return true;
}

void Fonts::load()
{
    interLoaded = loadInterFile("fonts/Inter-Regular.ttf", LOAD_SIZE, regularFont);
    if (!interLoaded)
    {
        // Fallback: raylib's built-in font for everything.
        regularFont = GetFontDefault();
        boldFont = GetFontDefault();
        titleFont = GetFontDefault();
        std::cout << "[FASTagram] Inter font not found - using the built-in font." << std::endl;
        return;
    }

    boldLoaded = loadInterFile("fonts/Inter-SemiBold.ttf", LOAD_SIZE, boldFont);
    if (!boldLoaded)
    {
        boldFont = regularFont;   // still Inter, just without the bold weight
    }

    titleLoaded = loadInterFile("fonts/Inter-Bold.ttf", LOAD_SIZE, titleFont);
    if (!titleLoaded)
    {
        titleFont = boldFont;     // titles fall back to semi-bold (or regular)
    }
}

void Fonts::unload()
{
    // Only unload what we loaded ourselves; the built-in font belongs to raylib.
    if (titleLoaded)
    {
        UnloadFont(titleFont);
    }
    if (boldLoaded)
    {
        UnloadFont(boldFont);
    }
    if (interLoaded)
    {
        UnloadFont(regularFont);
    }
    interLoaded = false;
    boldLoaded = false;
    titleLoaded = false;
}

void Fonts::drawTitle(const std::string& text, float x, float y, int size, Color colour)
{
    Vector2 position = { x, y };
    DrawTextEx(titleFont, text.c_str(), position, static_cast<float>(size), spacingFor(size), colour);
}

void Fonts::drawTitleCentred(const std::string& text, Rectangle area, int size, Color colour)
{
    float width = measureTitleWidth(text, size);
    float x = area.x + (area.width - width) / 2.0f;
    float y = area.y + (area.height - size) / 2.0f;
    drawTitle(text, x, y, size, colour);
}

float Fonts::measureTitleWidth(const std::string& text, int size)
{
    Vector2 measured = MeasureTextEx(titleFont, text.c_str(), static_cast<float>(size), spacingFor(size));
    return measured.x;
}

const Font& Fonts::pickFont(bool bold)
{
    if (bold)
    {
        return boldFont;
    }
    return regularFont;
}

// Inter already has good spacing between letters. The built-in font is tiny
// (10 px) and needs a little extra space when it is scaled up.
float Fonts::spacingFor(int size)
{
    if (interLoaded)
    {
        return 0.0f;
    }
    return size / 10.0f;
}

void Fonts::drawText(const std::string& text, float x, float y, int size,
                     Color colour, bool bold)
{
    Vector2 position = { x, y };
    DrawTextEx(pickFont(bold), text.c_str(), position, static_cast<float>(size),
               spacingFor(size), colour);
}

void Fonts::drawTextCentred(const std::string& text, Rectangle area, int size,
                            Color colour, bool bold)
{
    float width = measureWidth(text, size, bold);
    float x = area.x + (area.width - width) / 2.0f;
    float y = area.y + (area.height - size) / 2.0f;
    drawText(text, x, y, size, colour, bold);
}

float Fonts::measureWidth(const std::string& text, int size, bool bold)
{
    Vector2 measured = MeasureTextEx(pickFont(bold), text.c_str(), static_cast<float>(size),
                                     spacingFor(size));
    return measured.x;
}

std::string Fonts::fitText(const std::string& text, float maxWidth, int size, bool bold)
{
    if (measureWidth(text, size, bold) <= maxWidth)
    {
        return text;
    }

    // Remove one character at a time from the end until "text..." fits.
    std::string shorter = text;
    while (!shorter.empty() && measureWidth(shorter + "...", size, bold) > maxWidth)
    {
        shorter.pop_back();
    }
    return shorter + "...";
}

DynamicArray<std::string> Fonts::wrapText(const std::string& text, float maxWidth,
                                         int size, bool bold)
{
    DynamicArray<std::string> lines;
    std::string currentLine;
    std::string word;

    // Go through the text one character at a time and collect words.
    // A word is finished at a space (or at the very end of the text).
    for (std::size_t i = 0; i <= text.size(); i++)
    {
        bool endOfWord = (i == text.size() || text[i] == ' ');
        if (!endOfWord)
        {
            word += text[i];
            continue;
        }

        if (word.empty())
        {
            continue;
        }

        // Try adding the word to the current line.
        std::string candidate = currentLine;
        if (!candidate.empty())
        {
            candidate += " ";
        }
        candidate += word;

        if (measureWidth(candidate, size, bold) <= maxWidth || currentLine.empty())
        {
            currentLine = candidate;
        }
        else
        {
            // The word does not fit: finish this line and start a new one.
            lines.push_back(currentLine);
            currentLine = word;
        }
        word.clear();
    }

    if (!currentLine.empty())
    {
        lines.push_back(currentLine);
    }
    return lines;
}
