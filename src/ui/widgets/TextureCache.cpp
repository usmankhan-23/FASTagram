#include "ui/widgets/TextureCache.h"

#include <cmath>

#include "core/Theme.h"
#include "ui/widgets/Widget.h"

std::map<std::string, Texture2D> TextureCache::textures;
std::map<std::string, bool> TextureCache::failed;

const Texture2D* TextureCache::get(const std::string& imageName)
{
    if (imageName.empty())
    {
        return nullptr;
    }
    std::map<std::string, Texture2D>::iterator found = textures.find(imageName);
    if (found != textures.end())
    {
        return &found->second;
    }
    if (failed.find(imageName) != failed.end())
    {
        return nullptr;   // tried before and failed: do not read the disk every frame
    }

    // The program runs inside "resources", and images live in resources/images.
    std::string path = "images/" + imageName;
    Texture2D texture = LoadTexture(path.c_str());
    if (texture.id == 0)
    {
        failed[imageName] = true;
        return nullptr;
    }
    SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);   // smoother when scaled
    textures[imageName] = texture;
    return &textures[imageName];
}

void TextureCache::forget(const std::string& imageName)
{
    std::map<std::string, Texture2D>::iterator found = textures.find(imageName);
    if (found != textures.end())
    {
        UnloadTexture(found->second);
        textures.erase(found);
    }
    failed.erase(imageName);
}

void TextureCache::unloadAll()
{
    std::map<std::string, Texture2D>::iterator item;
    for (item = textures.begin(); item != textures.end(); ++item)
    {
        UnloadTexture(item->second);
    }
    textures.clear();
    failed.clear();
}

void TextureCache::drawPicture(const std::string& imageName, Rectangle area)
{
    const Texture2D* texture = get(imageName);
    if (texture == nullptr)
    {
        // Placeholder: a soft box with a simple "mountain" mark.
        const Theme& theme = Theme::current();
        DrawRectangleRec(area, Widget::toRaylib(theme.getPrimarySoft()));
        Vector2 a = { area.x + area.width * 0.25f, area.y + area.height * 0.7f };
        Vector2 b = { area.x + area.width * 0.75f, area.y + area.height * 0.7f };
        Vector2 c = { area.x + area.width * 0.5f, area.y + area.height * 0.35f };
        DrawTriangle(a, b, c, Widget::toRaylib(theme.getBorder()));
        return;
    }

    // Take the biggest part of the texture with the same shape as "area"
    // (from the middle), so the picture is never stretched.
    float textureWidth = static_cast<float>(texture->width);
    float textureHeight = static_cast<float>(texture->height);
    float areaRatio = area.width / area.height;
    Rectangle source = { 0.0f, 0.0f, textureWidth, textureHeight };
    if (textureWidth / textureHeight > areaRatio)
    {
        source.width = textureHeight * areaRatio;
        source.x = (textureWidth - source.width) / 2.0f;
    }
    else
    {
        source.height = textureWidth / areaRatio;
        source.y = (textureHeight - source.height) / 2.0f;
    }
    DrawTexturePro(*texture, source, area, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
}

bool TextureCache::drawCircle(const std::string& imageName, Vector2 centre, float radius)
{
    const Texture2D* texture = get(imageName);
    if (texture == nullptr)
    {
        return false;
    }
    return drawTextureCircle(*texture, centre, radius);
}

bool TextureCache::drawTextureCircle(const Texture2D& texture, Vector2 centre, float radius)
{
    if (texture.id == 0 || radius < 1.0f)
    {
        return false;
    }

    // raylib cannot cut a texture to a circle directly, so the circle is
    // drawn as thin horizontal strips: each strip is as wide as the circle
    // at that height, and shows the matching strip of the picture.
    int rows = static_cast<int>(radius * 2.0f);
    float scale = texture.height / (radius * 2.0f);
    for (int row = 0; row < rows; row++)
    {
        float dy = row + 0.5f - radius;                 // distance from the centre line
        float halfWidth = sqrtf(radius * radius - dy * dy);
        Rectangle destination = { centre.x - halfWidth, centre.y - radius + row, halfWidth * 2.0f, 1.0f };
        Rectangle source = { (radius - halfWidth) * scale, row * scale, halfWidth * 2.0f * scale, scale };
        DrawTexturePro(texture, source, destination, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
    }
    return true;
}
