#include "ui/widgets/AppMark.h"

#include "core/Theme.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

const float AppMark::GRID = 200.0f;

// The three parts in 200-grid units: x, y, width, height (corner radius 10).
static const float STEM[4]   = { 46.0f, 24.0f, 40.0f, 152.0f };
static const float TOP[4]    = { 92.0f, 24.0f, 68.0f, 38.0f };
static const float MIDDLE[4] = { 92.0f, 90.0f, 50.0f, 34.0f };
static const float CORNER = 10.0f;

Rectangle AppMark::toScreen(Vector2 centre, float size, float x, float y, float width, float height)
{
    float scale = size / GRID;
    float left = centre.x - size / 2.0f;
    float top = centre.y - size / 2.0f;
    Rectangle area = { left + x * scale, top + y * scale, width * scale, height * scale };
    return area;
}

void AppMark::drawWithColours(Vector2 centre, float size, Color stem, Color top, Color middle)
{
    float radius = CORNER * size / GRID;
    Widget::drawRoundedRect(toScreen(centre, size, STEM[0], STEM[1], STEM[2], STEM[3]), radius, stem);
    Widget::drawRoundedRect(toScreen(centre, size, TOP[0], TOP[1], TOP[2], TOP[3]), radius, top);
    Widget::drawRoundedRect(toScreen(centre, size, MIDDLE[0], MIDDLE[1], MIDDLE[2], MIDDLE[3]), radius, middle);
}

void AppMark::draw(Vector2 centre, float size, float opacity)
{
    const Theme& theme = Theme::current();
    drawWithColours(centre, size,
                    UiDraw::fade(Widget::toRaylib(theme.getMarkStem()), opacity),
                    UiDraw::fade(Widget::toRaylib(theme.getMarkTop()), opacity),
                    UiDraw::fade(Widget::toRaylib(theme.getMarkMiddle()), opacity));
}

void AppMark::drawMono(Vector2 centre, float size, Color colour)
{
    drawWithColours(centre, size, colour, colour, colour);
}
