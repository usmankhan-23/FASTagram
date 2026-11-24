#include "ui/widgets/Icons.h"

#include <cmath>
#include <vector>

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// A thick line with round ends (a small circle on each end looks softer).
void Icons::line(Vector2 start, Vector2 end, float thickness, Color colour)
{
    DrawLineEx(start, end, thickness, colour);
    DrawCircleV(start, thickness / 2.0f, colour);
    DrawCircleV(end, thickness / 2.0f, colour);
}

// A circle outline drawn as a ring (inner and outer radius).
void Icons::circleOutline(Vector2 centre, float radius, float thickness, Color colour)
{
    DrawRing(centre, radius - thickness / 2.0f, radius + thickness / 2.0f, 0.0f, 360.0f, 36, colour);
}

// Part of a circle outline. Angles are in degrees: 0 = right, 90 = down,
// 180 = left, 270 = up (raylib measures angles clockwise because y grows downwards).
void Icons::arc(Vector2 centre, float radius, float startAngle, float endAngle,
                float thickness, Color colour)
{
    DrawRing(centre, radius - thickness / 2.0f, radius + thickness / 2.0f,
             startAngle, endAngle, 24, colour);
}

// The heart uses the well-known "heart curve" formula. We calculate 40
// points around its edge and either fill them or connect them with lines.
void Icons::drawHeart(Vector2 centre, float size, float thickness, Color colour, bool filled)
{
    const int pointCount = 40;
    const float pi = 3.14159265f;
    float scale = size / 34.0f;   // the formula's heart is about 34 units wide

    std::vector<Vector2> edge;
    for (int i = 0; i < pointCount; i++)
    {
        float t = 2.0f * pi * i / pointCount;
        float x = 16.0f * std::pow(std::sin(t), 3.0f);
        float y = 13.0f * std::cos(t) - 5.0f * std::cos(2 * t) - 2.0f * std::cos(3 * t) - std::cos(4 * t);
        // The formula's y points up, but screen y points down, so we flip it.
        edge.push_back({ centre.x + x * scale, centre.y - y * scale - size * 0.05f });
    }

    if (filled)
    {
        // A triangle fan needs the centre first, then the edge points in
        // counter-clockwise order (on screen), then the first edge point again.
        std::vector<Vector2> fan;
        fan.push_back(centre);
        for (int i = pointCount - 1; i >= 0; i--)
        {
            fan.push_back(edge[i]);
        }
        fan.push_back(edge[pointCount - 1]);
        DrawTriangleFan(fan.data(), static_cast<int>(fan.size()), colour);
    }
    else
    {
        for (int i = 0; i < pointCount; i++)
        {
            Vector2 next = edge[(i + 1) % pointCount];
            DrawLineEx(edge[i], next, thickness, colour);
            DrawCircleV(edge[i], thickness / 2.0f, colour);
        }
    }
}

// Head (circle) and shoulders (half ring) - used by USER and USERS.
void Icons::drawPerson(Vector2 centre, float size, float thickness, Color colour)
{
    Vector2 head = { centre.x, centre.y - size * 0.18f };
    circleOutline(head, size * 0.17f, thickness, colour);

    Vector2 shoulders = { centre.x, centre.y + size * 0.42f };
    arc(shoulders, size * 0.32f, 180.0f, 360.0f, thickness, colour);
}

// ---------------------------------------------------------------------------
// Drawing each icon
// ---------------------------------------------------------------------------
// Every position is written as "centre plus a fraction of size", so the same
// code draws a 16 px or a 48 px icon.

void Icons::draw(Type type, Vector2 centre, float size, Color colour, bool filled)
{
    float t = size * 0.085f;          // line thickness
    if (t < 1.5f)
    {
        t = 1.5f;
    }
    float cx = centre.x;
    float cy = centre.y;
    float s = size;

    switch (type)
    {
    case HOME:
        line({ cx - 0.42f * s, cy - 0.02f * s }, { cx, cy - 0.40f * s }, t, colour);     // roof left
        line({ cx, cy - 0.40f * s }, { cx + 0.42f * s, cy - 0.02f * s }, t, colour);     // roof right
        line({ cx - 0.30f * s, cy - 0.10f * s }, { cx - 0.30f * s, cy + 0.38f * s }, t, colour);
        line({ cx + 0.30f * s, cy - 0.10f * s }, { cx + 0.30f * s, cy + 0.38f * s }, t, colour);
        line({ cx - 0.30f * s, cy + 0.38f * s }, { cx + 0.30f * s, cy + 0.38f * s }, t, colour);
        line({ cx - 0.08f * s, cy + 0.38f * s }, { cx - 0.08f * s, cy + 0.14f * s }, t, colour);  // door
        line({ cx + 0.08f * s, cy + 0.38f * s }, { cx + 0.08f * s, cy + 0.14f * s }, t, colour);
        line({ cx - 0.08f * s, cy + 0.14f * s }, { cx + 0.08f * s, cy + 0.14f * s }, t, colour);
        break;

    case SEARCH:
        circleOutline({ cx - 0.08f * s, cy - 0.08f * s }, 0.27f * s, t, colour);
        line({ cx + 0.13f * s, cy + 0.13f * s }, { cx + 0.40f * s, cy + 0.40f * s }, t, colour);
        break;

    case PLUS:
        DrawRectangleRoundedLinesEx({ cx - 0.42f * s, cy - 0.42f * s, 0.84f * s, 0.84f * s },
                                    0.45f, 8, t, colour);
        line({ cx - 0.20f * s, cy }, { cx + 0.20f * s, cy }, t, colour);
        line({ cx, cy - 0.20f * s }, { cx, cy + 0.20f * s }, t, colour);
        break;

    case BELL:
        arc({ cx, cy - 0.06f * s }, 0.26f * s, 180.0f, 360.0f, t, colour);                // dome
        line({ cx - 0.26f * s, cy - 0.06f * s }, { cx - 0.30f * s, cy + 0.24f * s }, t, colour);
        line({ cx + 0.26f * s, cy - 0.06f * s }, { cx + 0.30f * s, cy + 0.24f * s }, t, colour);
        line({ cx - 0.40f * s, cy + 0.24f * s }, { cx + 0.40f * s, cy + 0.24f * s }, t, colour);
        DrawCircleV({ cx, cy + 0.38f * s }, 0.08f * s, colour);                           // clapper
        line({ cx, cy - 0.32f * s }, { cx, cy - 0.40f * s }, t, colour);                  // top
        break;

    case USER:
        drawPerson(centre, s, t, colour);
        break;

    case HEART:
        drawHeart(centre, s * 0.9f, t, colour, filled);
        break;

    case COMMENT:
        DrawRectangleRoundedLinesEx({ cx - 0.40f * s, cy - 0.36f * s, 0.80f * s, 0.58f * s },
                                    0.5f, 8, t, colour);
        line({ cx - 0.18f * s, cy + 0.22f * s }, { cx - 0.26f * s, cy + 0.42f * s }, t, colour);  // tail
        line({ cx - 0.26f * s, cy + 0.42f * s }, { cx + 0.02f * s, cy + 0.22f * s }, t, colour);
        break;

    case SEND:
        // A paper plane pointing right.
        line({ cx - 0.40f * s, cy - 0.36f * s }, { cx + 0.42f * s, cy }, t, colour);
        line({ cx + 0.42f * s, cy }, { cx - 0.40f * s, cy + 0.36f * s }, t, colour);
        line({ cx - 0.40f * s, cy + 0.36f * s }, { cx - 0.22f * s, cy }, t, colour);
        line({ cx - 0.22f * s, cy }, { cx - 0.40f * s, cy - 0.36f * s }, t, colour);
        line({ cx - 0.22f * s, cy }, { cx + 0.42f * s, cy }, t, colour);
        break;

    case BOOKMARK:
        if (filled)
        {
            DrawRectangleV({ cx - 0.28f * s, cy - 0.40f * s }, { 0.56f * s, 0.62f * s }, colour);
            DrawTriangle({ cx - 0.28f * s, cy + 0.22f * s }, { cx - 0.28f * s, cy + 0.42f * s },
                         { cx, cy + 0.22f * s }, colour);
            DrawTriangle({ cx, cy + 0.22f * s }, { cx + 0.28f * s, cy + 0.42f * s },
                         { cx + 0.28f * s, cy + 0.22f * s }, colour);
        }
        line({ cx - 0.28f * s, cy - 0.40f * s }, { cx + 0.28f * s, cy - 0.40f * s }, t, colour);
        line({ cx - 0.28f * s, cy - 0.40f * s }, { cx - 0.28f * s, cy + 0.42f * s }, t, colour);
        line({ cx + 0.28f * s, cy - 0.40f * s }, { cx + 0.28f * s, cy + 0.42f * s }, t, colour);
        line({ cx - 0.28f * s, cy + 0.42f * s }, { cx, cy + 0.20f * s }, t, colour);
        line({ cx, cy + 0.20f * s }, { cx + 0.28f * s, cy + 0.42f * s }, t, colour);
        break;

    case BACK:
        line({ cx + 0.12f * s, cy - 0.32f * s }, { cx - 0.20f * s, cy }, t, colour);
        line({ cx - 0.20f * s, cy }, { cx + 0.12f * s, cy + 0.32f * s }, t, colour);
        break;

    case CLOSE:
        line({ cx - 0.28f * s, cy - 0.28f * s }, { cx + 0.28f * s, cy + 0.28f * s }, t, colour);
        line({ cx + 0.28f * s, cy - 0.28f * s }, { cx - 0.28f * s, cy + 0.28f * s }, t, colour);
        break;

    case GEAR:
    {
        // Eight teeth around a ring, plus a small hole in the middle.
        const float pi = 3.14159265f;
        for (int i = 0; i < 8; i++)
        {
            float angle = i * pi / 4.0f;
            Vector2 inner = { cx + std::cos(angle) * 0.26f * s, cy + std::sin(angle) * 0.26f * s };
            Vector2 outer = { cx + std::cos(angle) * 0.42f * s, cy + std::sin(angle) * 0.42f * s };
            DrawLineEx(inner, outer, t * 1.6f, colour);
        }
        circleOutline(centre, 0.28f * s, t, colour);
        circleOutline(centre, 0.10f * s, t, colour);
        break;
    }

    case DOTS:
        DrawCircleV({ cx - 0.30f * s, cy }, 0.08f * s, colour);
        DrawCircleV({ cx, cy }, 0.08f * s, colour);
        DrawCircleV({ cx + 0.30f * s, cy }, 0.08f * s, colour);
        break;

    case CHECK:
        line({ cx - 0.32f * s, cy + 0.02f * s }, { cx - 0.08f * s, cy + 0.26f * s }, t, colour);
        line({ cx - 0.08f * s, cy + 0.26f * s }, { cx + 0.34f * s, cy - 0.24f * s }, t, colour);
        break;

    case PIN:
        // A push-pin: round head, short collar and a needle.
        DrawCircleV({ cx, cy - 0.18f * s }, 0.20f * s, colour);
        line({ cx - 0.26f * s, cy + 0.06f * s }, { cx + 0.26f * s, cy + 0.06f * s }, t, colour);
        line({ cx, cy + 0.06f * s }, { cx, cy + 0.44f * s }, t, colour);
        break;

    case CALENDAR:
        DrawRectangleRoundedLinesEx({ cx - 0.38f * s, cy - 0.30f * s, 0.76f * s, 0.70f * s },
                                    0.25f, 6, t, colour);
        line({ cx - 0.38f * s, cy - 0.08f * s }, { cx + 0.38f * s, cy - 0.08f * s }, t, colour);
        line({ cx - 0.18f * s, cy - 0.42f * s }, { cx - 0.18f * s, cy - 0.22f * s }, t, colour);
        line({ cx + 0.18f * s, cy - 0.42f * s }, { cx + 0.18f * s, cy - 0.22f * s }, t, colour);
        break;

    case MEGAPHONE:
        // A cone opening to the right, with a small handle.
        line({ cx - 0.38f * s, cy - 0.12f * s }, { cx - 0.14f * s, cy - 0.12f * s }, t, colour);
        line({ cx - 0.14f * s, cy - 0.12f * s }, { cx + 0.36f * s, cy - 0.38f * s }, t, colour);
        line({ cx + 0.36f * s, cy - 0.38f * s }, { cx + 0.36f * s, cy + 0.38f * s }, t, colour);
        line({ cx + 0.36f * s, cy + 0.38f * s }, { cx - 0.14f * s, cy + 0.12f * s }, t, colour);
        line({ cx - 0.14f * s, cy + 0.12f * s }, { cx - 0.38f * s, cy + 0.12f * s }, t, colour);
        line({ cx - 0.38f * s, cy + 0.12f * s }, { cx - 0.38f * s, cy - 0.12f * s }, t, colour);
        line({ cx - 0.20f * s, cy + 0.12f * s }, { cx - 0.12f * s, cy + 0.38f * s }, t, colour);
        break;

    case USERS:
        // Two people: one behind (smaller, offset) and one in front.
        drawPerson({ cx + 0.16f * s, cy - 0.04f * s }, s * 0.75f, t, colour);
        drawPerson({ cx - 0.12f * s, cy + 0.04f * s }, s * 0.85f, t, colour);
        break;
    }
}

void Icons::drawAppMark(Vector2 centre, float size, Color colour)
{
    float t = size * 0.10f;   // line thickness
    float cx = centre.x;
    float cy = centre.y;
    float s = size;

    // The lens ring, with a small "flash" dot at the top right.
    circleOutline(centre, 0.44f * s, t, colour);
    DrawCircleV({ cx + 0.30f * s, cy - 0.30f * s }, t * 0.6f, colour);

    // The letter F inside the ring.
    line({ cx - 0.10f * s, cy - 0.22f * s }, { cx - 0.10f * s, cy + 0.24f * s }, t, colour);   // stem
    line({ cx - 0.10f * s, cy - 0.22f * s }, { cx + 0.16f * s, cy - 0.22f * s }, t, colour);   // top bar
    line({ cx - 0.10f * s, cy + 0.00f * s }, { cx + 0.10f * s, cy + 0.00f * s }, t, colour);   // middle bar
}

const char* Icons::getName(Type type)
{
    switch (type)
    {
    case HOME:      return "home";
    case SEARCH:    return "search";
    case PLUS:      return "plus";
    case BELL:      return "bell";
    case USER:      return "user";
    case HEART:     return "heart";
    case COMMENT:   return "comment";
    case SEND:      return "send";
    case BOOKMARK:  return "bookmark";
    case BACK:      return "back";
    case CLOSE:     return "close";
    case GEAR:      return "gear";
    case DOTS:      return "dots";
    case CHECK:     return "check";
    case PIN:       return "pin";
    case CALENDAR:  return "calendar";
    case MEGAPHONE: return "megaphone";
    case USERS:     return "users";
    }
    return "";
}
