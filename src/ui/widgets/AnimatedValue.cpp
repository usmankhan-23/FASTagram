#include "ui/widgets/AnimatedValue.h"

#include <cmath>

#include "ui/widgets/Easing.h"

// The spring is worked out in small fixed steps (1/120 s). Big frame times
// (a slow frame, or a window being dragged) are split into several steps, so
// the spring never "explodes" and behaves the same at every frame rate.
static const float SPRING_STEP = 1.0f / 120.0f;

// The spring counts as settled when it is this close and this slow.
static const float SPRING_REST_DISTANCE = 0.001f;
static const float SPRING_REST_SPEED = 0.01f;

AnimatedValue::AnimatedValue(float startValue)
    : value(startValue),
      target(startValue),
      startValue(startValue),
      elapsed(0.0f),
      duration(0.0f),
      curve(EASE_OUT_CUBIC),
      velocity(0.0f),
      stiffness(380.0f),
      damping(24.0f),
      mode(RESTING)
{
}

void AnimatedValue::animateTo(float newTarget, float seconds, Curve newCurve)
{
    if (seconds <= 0.0f)
    {
        snapTo(newTarget);
        return;
    }
    startValue = value;      // start from wherever we are now (even mid-animation)
    target = newTarget;
    elapsed = 0.0f;
    duration = seconds;
    curve = newCurve;
    velocity = 0.0f;
    mode = TWEENING;
}

void AnimatedValue::springTo(float newTarget, float newStiffness, float newDamping)
{
    target = newTarget;
    stiffness = newStiffness;
    damping = newDamping;
    mode = SPRINGING;        // the current velocity is kept, so motion stays smooth
}

void AnimatedValue::snapTo(float newValue)
{
    value = newValue;
    target = newValue;
    startValue = newValue;
    velocity = 0.0f;
    mode = RESTING;
}

void AnimatedValue::update(float seconds)
{
    if (mode == TWEENING)
    {
        elapsed += seconds;
        float progress = Easing::clamp01(elapsed / duration);

        float eased = progress;
        if (curve == EASE_OUT_CUBIC)
        {
            eased = Easing::easeOutCubic(progress);
        }
        else if (curve == EASE_OUT_BACK)
        {
            eased = Easing::easeOutBack(progress);
        }
        else
        {
            eased = Easing::easeInOutCubic(progress);
        }

        value = Easing::lerp(startValue, target, eased);
        if (progress >= 1.0f)
        {
            value = target;
            mode = RESTING;
        }
    }
    else if (mode == SPRINGING)
    {
        // Never simulate more than a quarter of a second at once.
        float timeLeft = seconds;
        if (timeLeft > 0.25f)
        {
            timeLeft = 0.25f;
        }

        while (timeLeft > 0.0f)
        {
            float step = SPRING_STEP;
            if (timeLeft < step)
            {
                step = timeLeft;
            }
            // Hooke's law: the pull grows with the distance to the target;
            // damping slows the movement down (like air resistance).
            float force = stiffness * (target - value) - damping * velocity;
            velocity += force * step;
            value += velocity * step;
            timeLeft -= step;
        }

        if (std::fabs(target - value) < SPRING_REST_DISTANCE && std::fabs(velocity) < SPRING_REST_SPEED)
        {
            snapTo(target);
        }
    }
}

float AnimatedValue::get() const
{
    return value;
}

float AnimatedValue::getTarget() const
{
    return target;
}

bool AnimatedValue::isMoving() const
{
    return mode != RESTING;
}
