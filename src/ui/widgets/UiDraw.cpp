#include "ui/widgets/UiDraw.h"

#include "core/Theme.h"
#include "ui/widgets/Easing.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

void UiDraw::card(Rectangle area, float radius)
{
    const Theme& theme = Theme::current();
    Widget::drawRoundedRect(area, radius, Widget::toRaylib(theme.getSurface()));
    Widget::drawRoundedOutline(area, radius, 1.0f, Widget::toRaylib(theme.getHairline()));
}

void UiDraw::raisedCard(Rectangle area, float radius)
{
    const Theme& theme = Theme::current();
    // On a white page a full-strength shadow reads as a heavy grey edge, so
    // light mode uses about a third; the hairline still marks the edge. On dark
    // pages the lighter "elevated" colour does most of the work.
    float strength = 0.35f;
    if (Theme::isDarkMode())
    {
        strength = 1.0f;
    }
    softShadow(area, radius, strength);
    Widget::drawRoundedRect(area, radius, Widget::toRaylib(theme.getElevated()));
    Widget::drawRoundedOutline(area, radius, 1.0f, Widget::toRaylib(theme.getHairline()));
}

void UiDraw::softShadow(Rectangle area, float radius, float strength)
{
    // Six layers: each one 2 px bigger on every side, moved down by as much
    // as it grows, and fainter, so together they fade out softly like a real
    // shadow falling BELOW the card (light from above: no grey halo on top).
    const int LAYERS = 6;
    float baseAlpha = 26.0f * Easing::clamp01(strength);   // 26 of 255 per layer at full strength
    for (int i = LAYERS; i >= 1; i--)
    {
        float grow = 2.0f * i;
        // Wider on the sides and longer at the bottom, but the top stays level
        // with the card's top (it grows up by "grow" and moves down by "grow").
        Rectangle layer = { area.x - grow, area.y,
                            area.width + 2.0f * grow, area.height + 2.0f * grow };
        float alpha = baseAlpha * (1.0f - static_cast<float>(i) / (LAYERS + 1));
        Color shade = { 0, 0, 0, static_cast<unsigned char>(alpha) };
        Widget::drawRoundedRect(layer, radius + grow, shade);
    }
}

void UiDraw::hairline(float x, float y, float width)
{
    Rectangle line = { x, y, width, 1.0f };
    DrawRectangleRec(line, Widget::toRaylib(Theme::current().getHairline()));
}

void UiDraw::gradientRing(Vector2 centre, float innerRadius, float outerRadius,
                          const Color* colours, int colourCount, float rotationDegrees,
                          float opacity)
{
    if (colourCount <= 0)
    {
        return;
    }

    // 60 pieces of 6 degrees each look perfectly round at avatar sizes.
    const int PIECES = 60;
    const float PIECE_ANGLE = 360.0f / PIECES;

    for (int i = 0; i < PIECES; i++)
    {
        // Where this piece is around the ring, from 0.0 to 1.0.
        float position = static_cast<float>(i) / PIECES;

        // Which two colours it sits between, and how far between them.
        // The last colour blends back into the first, so there is no seam.
        float scaled = position * colourCount;
        int first = static_cast<int>(scaled) % colourCount;
        int second = (first + 1) % colourCount;
        float amount = scaled - static_cast<int>(scaled);

        Color pieceColour = fade(mixColours(colours[first], colours[second], amount), opacity);
        float start = rotationDegrees + i * PIECE_ANGLE;
        // +0.5 degree overlap hides hairline gaps between neighbouring pieces.
        DrawRing(centre, innerRadius, outerRadius, start, start + PIECE_ANGLE + 0.5f, 2, pieceColour);
    }
}

Rectangle UiDraw::scaleAroundCentre(Rectangle area, float scale)
{
    float newWidth = area.width * scale;
    float newHeight = area.height * scale;
    Rectangle result = { area.x + (area.width - newWidth) / 2.0f,
                         area.y + (area.height - newHeight) / 2.0f,
                         newWidth, newHeight };
    return result;
}

Color UiDraw::mixColours(Color first, Color second, float amount)
{
    amount = Easing::clamp01(amount);
    Color result;
    result.r = static_cast<unsigned char>(Easing::lerp(first.r, second.r, amount));
    result.g = static_cast<unsigned char>(Easing::lerp(first.g, second.g, amount));
    result.b = static_cast<unsigned char>(Easing::lerp(first.b, second.b, amount));
    result.a = static_cast<unsigned char>(Easing::lerp(first.a, second.a, amount));
    return result;
}

Color UiDraw::fade(Color colour, float opacity)
{
    Color result = colour;
    result.a = static_cast<unsigned char>(colour.a * Easing::clamp01(opacity));
    return result;
}

void UiDraw::playButton(Vector2 centre, float radius)
{
    DrawCircleV(centre, radius, Color{ 0, 0, 0, 120 });
    // The triangle points right; it sits a little right of the centre so it
    // LOOKS centred (its weight is on the left).
    float size = radius * 0.5f;
    Vector2 top = { centre.x - size * 0.7f, centre.y - size };
    Vector2 bottom = { centre.x - size * 0.7f, centre.y + size };
    Vector2 tip = { centre.x + size * 1.1f, centre.y };
    DrawTriangle(top, bottom, tip, WHITE);   // raylib wants the corners anticlockwise
}

void UiDraw::videoMark(Rectangle picture, const std::string& durationLabel)
{
    float shorter = picture.width < picture.height ? picture.width : picture.height;
    float radius = shorter * 0.12f;
    if (radius > 30.0f)
    {
        radius = 30.0f;
    }
    if (radius < 9.0f)
    {
        radius = 9.0f;
    }
    playButton({ picture.x + picture.width / 2.0f, picture.y + picture.height / 2.0f }, radius);

    if (!durationLabel.empty() && picture.width >= 60.0f)
    {
        int fontSize = Theme::FONT_CAPTION;
        float pillWidth = Fonts::measureWidth(durationLabel, fontSize, true) + 14.0f;
        Rectangle pill = { picture.x + picture.width - pillWidth - 8.0f, picture.y + 8.0f, pillWidth, 20.0f };
        Widget::drawRoundedRect(pill, 10.0f, Color{ 0, 0, 0, 150 });
        Fonts::drawTextCentred(durationLabel, pill, fontSize, WHITE, true);
    }
}
