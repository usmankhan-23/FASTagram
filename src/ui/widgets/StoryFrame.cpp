#include "ui/widgets/StoryFrame.h"

Texture2D StoryFrame::makeTexture(const Picture& picture)
{
    if (picture.isEmpty())
    {
        return Texture2D{ 0, 0, 0, 0, 0 };
    }
    // raylib's Image only BORROWS our bytes here; LoadTextureFromImage
    // makes its own copy in graphics memory.
    Image image;
    image.data = const_cast<unsigned char*>(picture.getBytes());
    image.width = picture.getWidth();
    image.height = picture.getHeight();
    image.mipmaps = 1;
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    Texture2D texture = LoadTextureFromImage(image);
    SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    return texture;
}

void StoryFrame::drawCovering(const Texture2D& texture, Rectangle frame)
{
    if (texture.id == 0 || texture.width <= 0 || texture.height <= 0)
    {
        return;
    }
    float frameRatio = frame.width / frame.height;
    float textureRatio = static_cast<float>(texture.width) / texture.height;
    Rectangle source = { 0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height) };
    if (textureRatio > frameRatio)
    {
        // Wider than the frame: cut the sides.
        source.width = texture.height * frameRatio;
        source.x = (texture.width - source.width) / 2.0f;
    }
    else
    {
        // Taller than the frame: cut the top and bottom.
        source.height = texture.width / frameRatio;
        source.y = (texture.height - source.height) / 2.0f;
    }
    DrawTexturePro(texture, source, frame, { 0.0f, 0.0f }, 0.0f, WHITE);
}
