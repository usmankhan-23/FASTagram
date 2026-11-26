#include "ui/widgets/Icons.h"

#include <cmath>

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
// The icons are THIN OUTLINES with round ends and round corners (a small
// circle is drawn at every end and corner). Solid versions are used for the
// active tab and a liked heart.
//
// No memory is allocated while drawing: points are kept in small fixed-size
// arrays on the stack, so drawing icons every frame costs almost nothing.

static const float PI_VALUE = 3.14159265f;

// A line with round ends.
void Icons::line(Vector2 start, Vector2 end, float thickness, Color colour)
{
    DrawLineEx(start, end, thickness, colour);
    DrawCircleV(start, thickness / 2.0f, colour);
    DrawCircleV(end, thickness / 2.0f, colour);
}

void Icons::polyline(const Vector2* points, int count, bool closed, float thickness, Color colour)
{
    for (int i = 0; i + 1 < count; i++)
    {
        DrawLineEx(points[i], points[i + 1], thickness, colour);
    }
    if (closed && count > 2)
    {
        DrawLineEx(points[count - 1], points[0], thickness, colour);
    }
    // Round joins: a circle on every point hides the gaps at the corners.
    for (int i = 0; i < count; i++)
    {
        DrawCircleV(points[i], thickness / 2.0f, colour);
    }
}

// Fills a shape by drawing triangles from its middle point to each edge.
// This works for every shape used here (all of them can "see" every edge
// from the middle). raylib only draws triangles whose corners go round
// anti-clockwise on screen, so each triangle is checked and turned if needed.
void Icons::fillPolygon(const Vector2* points, int count, Color colour)
{
    if (count < 3)
    {
        return;
    }
    Vector2 middle = { 0.0f, 0.0f };
    for (int i = 0; i < count; i++)
    {
        middle.x += points[i].x;
        middle.y += points[i].y;
    }
    middle.x /= count;
    middle.y /= count;

    for (int i = 0; i < count; i++)
    {
        Vector2 a = points[i];
        Vector2 b = points[(i + 1) % count];
        // Cross product: its sign tells which way round the corners go.
        float cross = (a.x - middle.x) * (b.y - middle.y) - (a.y - middle.y) * (b.x - middle.x);
        if (cross < 0.0f)
        {
            DrawTriangle(middle, a, b, colour);
        }
        else
        {
            DrawTriangle(middle, b, a, colour);
        }
    }
}

// A circle outline drawn as a ring (inner and outer radius).
void Icons::circleOutline(Vector2 centre, float radius, float thickness, Color colour)
{
    DrawRing(centre, radius - thickness / 2.0f, radius + thickness / 2.0f, 0.0f, 360.0f, 48, colour);
}

// Part of a circle outline. Angles are in degrees: 0 = right, 90 = down,
// 180 = left, 270 = up (raylib measures angles clockwise because y grows downwards).
void Icons::arc(Vector2 centre, float radius, float startAngle, float endAngle,
                float thickness, Color colour)
{
    DrawRing(centre, radius - thickness / 2.0f, radius + thickness / 2.0f,
             startAngle, endAngle, 32, colour);
}

// The heart uses the well-known "heart curve" formula. We calculate 40
// points around its edge and either fill them or connect them with lines.
void Icons::drawHeart(Vector2 centre, float size, float thickness, Color colour, bool filled)
{
    const int POINT_COUNT = 40;
    float scale = size / 34.0f;   // the formula's heart is about 34 units wide

    Vector2 edge[POINT_COUNT];
    for (int i = 0; i < POINT_COUNT; i++)
    {
        float t = 2.0f * PI_VALUE * i / POINT_COUNT;
        float x = 16.0f * std::pow(std::sin(t), 3.0f);
        float y = 13.0f * std::cos(t) - 5.0f * std::cos(2 * t) - 2.0f * std::cos(3 * t) - std::cos(4 * t);
        // The formula's y points up, but screen y points down, so we flip it.
        edge[i] = { centre.x + x * scale, centre.y - y * scale - size * 0.05f };
    }

    if (filled)
    {
        fillPolygon(edge, POINT_COUNT, colour);
    }
    polyline(edge, POINT_COUNT, true, thickness, colour);
}

// Head (circle) and shoulders (half ring) - used by USER and USERS.
void Icons::drawPerson(Vector2 centre, float size, float thickness, Color colour, bool filled)
{
    Vector2 head = { centre.x, centre.y - size * 0.17f };
    Vector2 shoulders = { centre.x, centre.y + size * 0.42f };
    if (filled)
    {
        DrawCircleV(head, size * 0.17f + thickness / 2.0f, colour);
        DrawCircleSector(shoulders, size * 0.32f + thickness / 2.0f, 180.0f, 360.0f, 32, colour);
        return;
    }
    circleOutline(head, size * 0.17f, thickness, colour);
    arc(shoulders, size * 0.32f, 180.0f, 360.0f, thickness, colour);
}

// ---------------------------------------------------------------------------
// Drawing each icon
// ---------------------------------------------------------------------------
// Every position is written as "centre plus a fraction of size", so the same
// code draws a 16 px or a 48 px icon.

void Icons::draw(Type type, Vector2 centre, float size, Color colour, bool filled)
{
    float t = size * 0.075f;          // line thickness: thin, like the reference apps
    if (t < 1.4f)
    {
        t = 1.4f;
    }
    float cx = centre.x;
    float cy = centre.y;
    float s = size;

    switch (type)
    {
    case HOME:
    {
        // A house with a pointed roof; the outline version has a door.
        Vector2 house[5] = {
            { cx - 0.36f * s, cy + 0.38f * s }, { cx - 0.36f * s, cy - 0.06f * s },
            { cx, cy - 0.38f * s },
            { cx + 0.36f * s, cy - 0.06f * s }, { cx + 0.36f * s, cy + 0.38f * s }
        };
        if (filled)
        {
            fillPolygon(house, 5, colour);
            polyline(house, 5, true, t, colour);
        }
        else
        {
            polyline(house, 5, true, t, colour);
            Vector2 door[4] = {
                { cx - 0.09f * s, cy + 0.38f * s }, { cx - 0.09f * s, cy + 0.12f * s },
                { cx + 0.09f * s, cy + 0.12f * s }, { cx + 0.09f * s, cy + 0.38f * s }
            };
            polyline(door, 4, false, t, colour);
        }
        break;
    }

    case SEARCH:
    {
        // The active search icon is simply drawn bolder.
        float weight = t;
        if (filled)
        {
            weight = t * 1.6f;
        }
        circleOutline({ cx - 0.07f * s, cy - 0.07f * s }, 0.28f * s, weight, colour);
        line({ cx + 0.14f * s, cy + 0.14f * s }, { cx + 0.38f * s, cy + 0.38f * s }, weight, colour);
        break;
    }

    case PLUS:
        if (filled)
        {
            DrawRectangleRounded({ cx - 0.42f * s, cy - 0.42f * s, 0.84f * s, 0.84f * s }, 0.45f, 8, colour);
            // The plus is "cut out" by drawing it in the opposite colour (white on
            // black, black on white), which matches the screen background.
            Color cut = { 0, 0, 0, 0 };
            cut.r = static_cast<unsigned char>(255 - colour.r);
            cut.g = static_cast<unsigned char>(255 - colour.g);
            cut.b = static_cast<unsigned char>(255 - colour.b);
            cut.a = colour.a;
            line({ cx - 0.18f * s, cy }, { cx + 0.18f * s, cy }, t * 1.2f, cut);
            line({ cx, cy - 0.18f * s }, { cx, cy + 0.18f * s }, t * 1.2f, cut);
        }
        else
        {
            DrawRectangleRoundedLinesEx({ cx - 0.42f * s, cy - 0.42f * s, 0.84f * s, 0.84f * s },
                                        0.45f, 8, t, colour);
            line({ cx - 0.18f * s, cy }, { cx + 0.18f * s, cy }, t, colour);
            line({ cx, cy - 0.18f * s }, { cx, cy + 0.18f * s }, t, colour);
        }
        break;

    case BELL:
    {
        // Dome (half circle), sides flaring out, a rim and a small clapper.
        Vector2 body[12];
        int n = 0;
        for (int i = 0; i <= 8; i++)
        {
            float angle = PI_VALUE + PI_VALUE * i / 8.0f;          // 180 -> 360 degrees
            body[n] = { cx + std::cos(angle) * 0.26f * s, cy - 0.08f * s + std::sin(angle) * 0.26f * s };
            n++;
        }
        body[n] = { cx + 0.30f * s, cy + 0.20f * s };
        n++;
        body[n] = { cx - 0.30f * s, cy + 0.20f * s };
        n++;
        if (filled)
        {
            fillPolygon(body, n, colour);
            polyline(body, n, true, t, colour);
        }
        else
        {
            polyline(body, n, true, t, colour);
        }
        line({ cx - 0.38f * s, cy + 0.22f * s }, { cx + 0.38f * s, cy + 0.22f * s }, t, colour);   // rim
        arc({ cx, cy + 0.30f * s }, 0.08f * s, 0.0f, 180.0f, t, colour);                            // clapper
        break;
    }

    case USER:
        drawPerson(centre, s, t, colour, filled);
        break;

    case HEART:
        drawHeart(centre, s * 0.9f, t, colour, filled);
        break;

    case COMMENT:
    {
        // A round speech bubble with a small tail at the bottom left.
        circleOutline({ cx, cy - 0.02f * s }, 0.36f * s, t, colour);
        Vector2 tail[3] = {
            { cx - 0.26f * s, cy + 0.24f * s }, { cx - 0.38f * s, cy + 0.38f * s }, { cx - 0.14f * s, cy + 0.32f * s }
        };
        polyline(tail, 3, false, t, colour);
        break;
    }

    case SEND:
    {
        // A paper plane pointing to the top right.
        Vector2 plane[4] = {
            { cx - 0.40f * s, cy - 0.02f * s }, { cx + 0.40f * s, cy - 0.38f * s },
            { cx + 0.06f * s, cy + 0.40f * s }, { cx - 0.06f * s, cy + 0.08f * s }
        };
        polyline(plane, 4, true, t, colour);
        line({ cx - 0.06f * s, cy + 0.08f * s }, { cx + 0.40f * s, cy - 0.38f * s }, t, colour);
        break;
    }

    case BOOKMARK:
    {
        Vector2 mark[5] = {
            { cx - 0.28f * s, cy - 0.40f * s }, { cx + 0.28f * s, cy - 0.40f * s },
            { cx + 0.28f * s, cy + 0.42f * s }, { cx, cy + 0.18f * s }, { cx - 0.28f * s, cy + 0.42f * s }
        };
        if (filled)
        {
            // Two convex halves, so the notch at the bottom stays open.
            Vector2 left[4] = { mark[0], { cx, cy - 0.40f * s }, mark[3], mark[4] };
            Vector2 right[4] = { { cx, cy - 0.40f * s }, mark[1], mark[2], mark[3] };
            fillPolygon(left, 4, colour);
            fillPolygon(right, 4, colour);
        }
        polyline(mark, 5, true, t, colour);
        break;
    }

    case BACK:
    {
        Vector2 arrow[3] = { { cx + 0.12f * s, cy - 0.32f * s }, { cx - 0.20f * s, cy }, { cx + 0.12f * s, cy + 0.32f * s } };
        polyline(arrow, 3, false, t * 1.15f, colour);
        break;
    }

    case CLOSE:
        line({ cx - 0.26f * s, cy - 0.26f * s }, { cx + 0.26f * s, cy + 0.26f * s }, t, colour);
        line({ cx + 0.26f * s, cy - 0.26f * s }, { cx - 0.26f * s, cy + 0.26f * s }, t, colour);
        break;

    case GEAR:
    {
        // Eight short rounded teeth around a ring, plus a hole in the middle.
        for (int i = 0; i < 8; i++)
        {
            float angle = i * PI_VALUE / 4.0f;
            Vector2 inner = { cx + std::cos(angle) * 0.30f * s, cy + std::sin(angle) * 0.30f * s };
            Vector2 outer = { cx + std::cos(angle) * 0.41f * s, cy + std::sin(angle) * 0.41f * s };
            line(inner, outer, t * 1.5f, colour);
        }
        circleOutline(centre, 0.29f * s, t, colour);
        circleOutline(centre, 0.11f * s, t, colour);
        break;
    }

    case DOTS:
        DrawCircleV({ cx - 0.28f * s, cy }, 0.065f * s + 0.5f, colour);
        DrawCircleV({ cx, cy }, 0.065f * s + 0.5f, colour);
        DrawCircleV({ cx + 0.28f * s, cy }, 0.065f * s + 0.5f, colour);
        break;

    case CHECK:
    {
        Vector2 tick[3] = { { cx - 0.32f * s, cy + 0.02f * s }, { cx - 0.08f * s, cy + 0.26f * s }, { cx + 0.34f * s, cy - 0.24f * s } };
        polyline(tick, 3, false, t * 1.15f, colour);
        break;
    }

    case PIN:
        // A push-pin: round head, short collar and a needle.
        circleOutline({ cx, cy - 0.18f * s }, 0.18f * s, t, colour);
        line({ cx - 0.26f * s, cy + 0.06f * s }, { cx + 0.26f * s, cy + 0.06f * s }, t, colour);
        line({ cx, cy + 0.06f * s }, { cx, cy + 0.44f * s }, t, colour);
        break;

    case CALENDAR:
        DrawRectangleRoundedLinesEx({ cx - 0.38f * s, cy - 0.30f * s, 0.76f * s, 0.70f * s },
                                    0.25f, 8, t, colour);
        line({ cx - 0.38f * s, cy - 0.08f * s }, { cx + 0.38f * s, cy - 0.08f * s }, t, colour);
        line({ cx - 0.18f * s, cy - 0.42f * s }, { cx - 0.18f * s, cy - 0.22f * s }, t, colour);
        line({ cx + 0.18f * s, cy - 0.42f * s }, { cx + 0.18f * s, cy - 0.22f * s }, t, colour);
        break;

    case MEGAPHONE:
    {
        // A cone opening to the right, with a small handle.
        Vector2 cone[6] = {
            { cx - 0.38f * s, cy - 0.12f * s }, { cx - 0.14f * s, cy - 0.12f * s }, { cx + 0.36f * s, cy - 0.38f * s },
            { cx + 0.36f * s, cy + 0.38f * s }, { cx - 0.14f * s, cy + 0.12f * s }, { cx - 0.38f * s, cy + 0.12f * s }
        };
        polyline(cone, 6, true, t, colour);
        line({ cx - 0.20f * s, cy + 0.12f * s }, { cx - 0.12f * s, cy + 0.38f * s }, t, colour);
        break;
    }

    case USERS:
        // Two people: one behind (smaller, offset) and one in front.
        drawPerson({ cx + 0.16f * s, cy - 0.04f * s }, s * 0.75f, t, colour, false);
        drawPerson({ cx - 0.12f * s, cy + 0.04f * s }, s * 0.85f, t, colour, false);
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
