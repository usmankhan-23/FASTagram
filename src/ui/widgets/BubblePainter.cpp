#include "ui/widgets/BubblePainter.h"

#include "core/DynamicArray.h"

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/Widget.h"

static const float BUBBLE_RADIUS = 18.0f;

BubblePainter::BubblePainter(float widest, bool isMine)
    : maxWidth(widest),
      mine(isMine),
      drawing(false),
      bubble({ 0.0f, 0.0f, 0.0f, 0.0f }),
      width(0.0f),
      height(0.0f)
{
}

void BubblePainter::startDrawing(Rectangle place)
{
    drawing = true;
    bubble = place;
}

float BubblePainter::getWidth() const
{
    return width;
}

float BubblePainter::getHeight() const
{
    return height;
}

void BubblePainter::paintText(const std::string& text)
{
    DynamicArray<std::string> lines = Fonts::wrapText(text, maxWidth - PADDING * 2.0f, MESSAGE_FONT);

    if (!drawing)
    {
        // Measuring: as wide as the widest line, as tall as all lines.
        float widest = 0.0f;
        for (std::size_t i = 0; i < lines.size(); i++)
        {
            float lineWidth = Fonts::measureWidth(lines[i], MESSAGE_FONT);
            if (lineWidth > widest)
            {
                widest = lineWidth;
            }
        }
        width = widest + PADDING * 2.0f;
        height = lines.size() * 20.0f + PADDING * 2.0f - 4.0f;
        return;
    }

    // Drawing: mine in the link blue with white text on the right; theirs in a
    // soft grey on the left. Round corners (18 px) like a pill for short messages.
    const Theme& theme = Theme::current();
    Color fill = Widget::toRaylib(theme.getPrimarySoft());
    Color textColour = Widget::toRaylib(theme.getTextMain());
    if (mine)
    {
        fill = Widget::toRaylib(theme.getLink());
        textColour = WHITE;
    }
    Widget::drawRoundedRect(bubble, BUBBLE_RADIUS, fill);
    for (std::size_t i = 0; i < lines.size(); i++)
    {
        Fonts::drawText(lines[i], bubble.x + PADDING, bubble.y + PADDING - 2.0f + i * 20.0f, MESSAGE_FONT, textColour);
    }
}

void BubblePainter::paintPicture(const std::string& imageName)
{
    if (!drawing)
    {
        width = static_cast<float>(PHOTO_SIZE + PADDING);
        height = static_cast<float>(PHOTO_SIZE + PADDING);
        return;
    }
    // A photo: the picture in a soft frame with a hairline edge.
    const Theme& theme = Theme::current();
    Widget::drawRoundedRect(bubble, BUBBLE_RADIUS, Widget::toRaylib(theme.getPrimarySoft()));
    Rectangle picture = { bubble.x + PADDING / 2.0f, bubble.y + PADDING / 2.0f,
                          static_cast<float>(PHOTO_SIZE), static_cast<float>(PHOTO_SIZE) };
    TextureCache::drawPicture(imageName, picture);
    Widget::drawRoundedOutline(bubble, BUBBLE_RADIUS, 1.0f, Widget::toRaylib(theme.getHairline()));
}
