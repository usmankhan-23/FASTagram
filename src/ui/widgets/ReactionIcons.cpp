#include "ui/widgets/ReactionIcons.h"

static const Color FACE_YELLOW = { 255, 204, 77, 255 };
static const Color FACE_EDGE = { 230, 165, 40, 255 };
static const Color FACE_DARK = { 102, 69, 25, 255 };
static const Color HEART_RED = { 242, 54, 87, 255 };
static const Color TEAR_BLUE = { 92, 173, 236, 255 };
static const Color FLAME_ORANGE = { 255, 120, 40, 255 };
static const Color FLAME_YELLOW = { 255, 214, 80, 255 };

void ReactionIcons::face(Vector2 centre, float radius)
{
    DrawCircleV(centre, radius, FACE_EDGE);
    DrawCircleV(centre, radius * 0.92f, FACE_YELLOW);
}

void ReactionIcons::draw(ReactionSet::Kind kind, Vector2 centre, float size)
{
    float r = size / 2.0f;
    switch (kind)
    {
    case ReactionSet::LOVE:
    {
        // Two circles and a triangle make a heart.
        float lobe = r * 0.52f;
        DrawCircleV({ centre.x - lobe * 0.9f, centre.y - r * 0.22f }, lobe, HEART_RED);
        DrawCircleV({ centre.x + lobe * 0.9f, centre.y - r * 0.22f }, lobe, HEART_RED);
        DrawTriangle({ centre.x - r * 0.95f, centre.y - r * 0.05f }, { centre.x, centre.y + r * 0.85f },
                     { centre.x + r * 0.95f, centre.y - r * 0.05f }, HEART_RED);
        break;
    }
    case ReactionSet::LAUGH:
    {
        face(centre, r);
        // Squeezed eyes ("^ ^") and a wide open smile.
        float eyeY = centre.y - r * 0.25f;
        float thick = r * 0.12f;
        DrawLineEx({ centre.x - r * 0.5f, eyeY }, { centre.x - r * 0.3f, eyeY - r * 0.15f }, thick, FACE_DARK);
        DrawLineEx({ centre.x - r * 0.3f, eyeY - r * 0.15f }, { centre.x - r * 0.1f, eyeY }, thick, FACE_DARK);
        DrawLineEx({ centre.x + r * 0.1f, eyeY }, { centre.x + r * 0.3f, eyeY - r * 0.15f }, thick, FACE_DARK);
        DrawLineEx({ centre.x + r * 0.3f, eyeY - r * 0.15f }, { centre.x + r * 0.5f, eyeY }, thick, FACE_DARK);
        DrawCircleSector({ centre.x, centre.y + r * 0.08f }, r * 0.55f, 0.0f, 180.0f, 16, FACE_DARK);
        DrawCircleSector({ centre.x, centre.y + r * 0.08f }, r * 0.4f, 20.0f, 160.0f, 12, { 240, 90, 90, 255 });
        break;
    }
    case ReactionSet::WOW:
    {
        face(centre, r);
        DrawCircleV({ centre.x - r * 0.32f, centre.y - r * 0.22f }, r * 0.11f, FACE_DARK);
        DrawCircleV({ centre.x + r * 0.32f, centre.y - r * 0.22f }, r * 0.11f, FACE_DARK);
        DrawEllipse(static_cast<int>(centre.x), static_cast<int>(centre.y + r * 0.35f), r * 0.2f, r * 0.27f,
                    FACE_DARK);
        break;
    }
    case ReactionSet::SAD:
    {
        face(centre, r);
        DrawCircleV({ centre.x - r * 0.32f, centre.y - r * 0.18f }, r * 0.1f, FACE_DARK);
        DrawCircleV({ centre.x + r * 0.32f, centre.y - r * 0.18f }, r * 0.1f, FACE_DARK);
        // A frown (the lower half of a ring, upside down) and a tear.
        DrawRing({ centre.x, centre.y + r * 0.62f }, r * 0.28f, r * 0.4f, 200.0f, 340.0f, 12, FACE_DARK);
        DrawCircleV({ centre.x + r * 0.42f, centre.y + r * 0.12f }, r * 0.13f, TEAR_BLUE);
        DrawTriangle({ centre.x + r * 0.42f, centre.y - r * 0.12f }, { centre.x + r * 0.3f, centre.y + r * 0.1f },
                     { centre.x + r * 0.54f, centre.y + r * 0.1f }, TEAR_BLUE);
        break;
    }
    case ReactionSet::FIRE:
    {
        // An outer orange flame and an inner yellow one (circle + tip).
        DrawCircleV({ centre.x, centre.y + r * 0.3f }, r * 0.62f, FLAME_ORANGE);
        DrawTriangle({ centre.x - r * 0.6f, centre.y + r * 0.2f }, { centre.x + r * 0.6f, centre.y + r * 0.2f },
                     { centre.x + r * 0.1f, centre.y - r * 0.95f }, FLAME_ORANGE);
        DrawCircleV({ centre.x, centre.y + r * 0.45f }, r * 0.34f, FLAME_YELLOW);
        DrawTriangle({ centre.x - r * 0.32f, centre.y + r * 0.4f }, { centre.x + r * 0.32f, centre.y + r * 0.4f },
                     { centre.x, centre.y - r * 0.25f }, FLAME_YELLOW);
        break;
    }
    case ReactionSet::CLAP:
    {
        // Two tilted palms meeting, with three small "clap" lines above.
        Rectangle palm = { centre.x, centre.y + r * 0.15f, r * 0.62f, r * 1.05f };
        DrawRectanglePro(palm, { r * 0.31f, r * 0.52f }, -18.0f, FACE_EDGE);
        DrawRectanglePro({ centre.x - r * 0.12f, centre.y + r * 0.18f, r * 0.6f, r * 1.0f },
                         { r * 0.3f, r * 0.5f }, 18.0f, FACE_YELLOW);
        DrawLineEx({ centre.x - r * 0.55f, centre.y - r * 0.6f }, { centre.x - r * 0.75f, centre.y - r * 0.85f },
                   r * 0.1f, FACE_EDGE);
        DrawLineEx({ centre.x, centre.y - r * 0.68f }, { centre.x, centre.y - r * 0.98f }, r * 0.1f, FACE_EDGE);
        DrawLineEx({ centre.x + r * 0.55f, centre.y - r * 0.6f }, { centre.x + r * 0.75f, centre.y - r * 0.85f },
                   r * 0.1f, FACE_EDGE);
        break;
    }
    default:
        break;   // NONE: nothing to draw
    }
}
