#pragma once

#include "raylib.h"

// ParticleBurst is the little "confetti" burst around the big heart when a
// picture is double-clicked to like it.
//
// It is a FIXED array of particles (no new/delete, no vectors), so starting
// and drawing a burst never allocates memory. Each particle flies outwards
// from the centre, slows down, shrinks and fades. The colours are the
// FASTagram mark's orange, pink and yellow, plus the like pink.
//
// Usage: burst.start(centre, size);  every frame: burst.update(GetFrameTime());
//        in draw: burst.draw();
class ParticleBurst
{
public:
    ParticleBurst();

    // Starts a new burst around "centre"; "size" (pixels) sets how far it reaches.
    void start(Vector2 centre, float size);

    void update(float seconds);
    void draw() const;
    bool isActive() const;

private:
    static const int COUNT = 12;
    static constexpr float LIFE_SECONDS = 0.6f;

    Vector2 positions[COUNT];
    Vector2 velocities[COUNT];
    float radii[COUNT];
    float age;          // seconds since start(); the burst is over after LIFE_SECONDS
    bool active;
};
