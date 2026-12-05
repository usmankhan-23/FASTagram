#pragma once

#include "raylib.h"
#include "models/ReactionSet.h"

// ReactionIcons draws the six reaction "emoji" (love, haha, wow, sad, fire,
// clap) with raylib shapes.
//
// Why drawn in code? The app's font (Inter) and raylib's text drawing have
// no colour emoji, so an emoji character would show as an empty box. Simple
// vector drawings keep the look the same everywhere and need no image files
// (handbook section 8: icons drawable in code). This is the documented
// fallback for colour emoji (bonus B4 was not taken).
//
// All functions are static and only DRAW (like Icons and UiDraw).
class ReactionIcons
{
public:
    // Draws "kind" centred at "centre", "size" pixels across.
    static void draw(ReactionSet::Kind kind, Vector2 centre, float size);

private:
    static void face(Vector2 centre, float radius);
};
