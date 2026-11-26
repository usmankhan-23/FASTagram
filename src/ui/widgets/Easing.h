#pragma once

// Easing turns a straight 0 -> 1 progress value into a curve that "feels"
// natural, so animations speed up and slow down instead of moving like a
// robot.
//
// Every function takes "t" = how far the animation is (0.0 = start,
// 1.0 = end) and returns the eased position (also 0.0 to 1.0, except
// easeOutBack, which goes a little past 1.0 before settling).
//
// All functions are static, like Fonts and Icons: there is no Easing object.
// Example: float eased = Easing::easeOutCubic(0.5f);   // about 0.875
class Easing
{
public:
    // Starts fast and slows down gently at the end (the most common UI curve).
    static float easeOutCubic(float t);

    // Like easeOutCubic but overshoots slightly and comes back,
    // which gives a small "pop" (used for the like heart and badges).
    static float easeOutBack(float t);

    // Speeds up and then slows down (used for crossfades).
    static float easeInOutCubic(float t);

    // Keeps a value between 0 and 1.
    static float clamp01(float t);

    // Linear interpolation: the value "amount" of the way from start to end.
    static float lerp(float start, float end, float amount);
};
