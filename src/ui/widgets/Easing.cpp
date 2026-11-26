#include "ui/widgets/Easing.h"

float Easing::clamp01(float t)
{
    if (t < 0.0f)
    {
        return 0.0f;
    }
    if (t > 1.0f)
    {
        return 1.0f;
    }
    return t;
}

float Easing::lerp(float start, float end, float amount)
{
    return start + (end - start) * amount;
}

// 1 - (1 - t)^3 : fast at the start, very gentle at the end.
float Easing::easeOutCubic(float t)
{
    t = clamp01(t);
    float remaining = 1.0f - t;
    return 1.0f - remaining * remaining * remaining;
}

// The standard "back" curve. OVERSHOOT controls how far it goes past 1.0
// (1.70158 is the usual value and gives about a 10% overshoot).
float Easing::easeOutBack(float t)
{
    const float OVERSHOOT = 1.70158f;
    const float C3 = OVERSHOOT + 1.0f;
    t = clamp01(t);
    float x = t - 1.0f;
    return 1.0f + C3 * x * x * x + OVERSHOOT * x * x;
}

// First half: speeds up like t^3. Second half: the mirror image, slowing down.
float Easing::easeInOutCubic(float t)
{
    t = clamp01(t);
    if (t < 0.5f)
    {
        return 4.0f * t * t * t;
    }
    float x = -2.0f * t + 2.0f;
    return 1.0f - (x * x * x) / 2.0f;
}
