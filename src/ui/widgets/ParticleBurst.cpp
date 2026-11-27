#include "ui/widgets/ParticleBurst.h"

#include <cmath>

#include "core/Theme.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float PI_VALUE = 3.14159265f;

// How quickly the particles slow down (share of speed kept per second).
static const float DRAG_PER_SECOND = 0.04f;

ParticleBurst::ParticleBurst()
    : age(0.0f),
      active(false)
{
    for (int i = 0; i < COUNT; i++)
    {
        positions[i] = { 0.0f, 0.0f };
        velocities[i] = { 0.0f, 0.0f };
        radii[i] = 0.0f;
    }
}

void ParticleBurst::start(Vector2 centre, float size)
{
    // Particles leave evenly around a circle. Every second one is a bit
    // faster and smaller, so the burst does not look like a perfect ring.
    // (No random numbers: the burst looks the same every time.)
    // They start at the edge of the big heart (half of "size" from the centre)
    // so they are visible straight away.
    for (int i = 0; i < COUNT; i++)
    {
        float angle = 2.0f * PI_VALUE * i / COUNT + 0.2f;
        float speed = size * 5.0f;
        float radius = size * 0.09f;
        if (i % 2 == 1)
        {
            speed = size * 6.5f;
            radius = size * 0.065f;
        }
        Vector2 direction = { std::cos(angle), std::sin(angle) };
        positions[i] = { centre.x + direction.x * size * 0.5f, centre.y + direction.y * size * 0.5f };
        velocities[i] = { direction.x * speed, direction.y * speed };
        radii[i] = radius;
    }
    age = 0.0f;
    active = true;
}

void ParticleBurst::update(float seconds)
{
    if (!active)
    {
        return;
    }
    age += seconds;
    if (age >= LIFE_SECONDS)
    {
        active = false;
        return;
    }

    // Move, then slow down (frame-rate independent: pow of the drag per second).
    float keep = std::pow(DRAG_PER_SECOND, seconds);
    for (int i = 0; i < COUNT; i++)
    {
        positions[i].x += velocities[i].x * seconds;
        positions[i].y += velocities[i].y * seconds;
        velocities[i].x *= keep;
        velocities[i].y *= keep;
    }
}

void ParticleBurst::draw() const
{
    if (!active)
    {
        return;
    }
    const Theme& theme = Theme::current();
    Color colours[4] = { Widget::toRaylib(theme.getLike()), Widget::toRaylib(theme.getMarkStem()),
                         Widget::toRaylib(theme.getMarkTop()), Widget::toRaylib(theme.getMarkMiddle()) };

    float life = age / LIFE_SECONDS;          // 0 at the start, 1 at the end
    float fade = 1.0f - life * life;          // stays bright, then fades quickly
    float shrink = 1.0f - 0.6f * life;
    for (int i = 0; i < COUNT; i++)
    {
        DrawCircleV(positions[i], radii[i] * shrink, UiDraw::fade(colours[i % 4], fade));
    }
}

bool ParticleBurst::isActive() const
{
    return active;
}
