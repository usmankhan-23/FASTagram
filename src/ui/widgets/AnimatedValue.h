#pragma once

// AnimatedValue is one number that MOVES smoothly to a new target over time,
// instead of jumping (a "tween"). Widgets use it for scale, opacity,
// positions and so on.
//
// Two ways of moving:
//   - TWEEN  : goes from where it is to the target in a fixed time
//              ("duration"), shaped by an easing curve (see Easing).
//   - SPRING : behaves like a weight on a spring: it is pulled towards the
//              target, may swing past it a little, and settles. Good for
//              things that should feel physical (a pressed button, a badge).
//
// FRAME-RATE INDEPENDENT: update() is given the seconds since the last frame
// (GetFrameTime()), so an animation takes the same time at 30, 60 or 144 FPS.
//
// No memory is allocated: an AnimatedValue is just a few floats, so it can
// live inside any widget as a normal member.
//
// Usage:
//   AnimatedValue scale(1.0f);                 // starts at 1.0
//   scale.animateTo(1.3f, 0.2f, AnimatedValue::EASE_OUT_BACK);
//   every frame (in update):  scale.update(GetFrameTime());
//   in draw:                  float s = scale.get();
class AnimatedValue
{
public:
    // The curve used by animateTo().
    enum Curve { EASE_OUT_CUBIC, EASE_OUT_BACK, EASE_IN_OUT_CUBIC };

    explicit AnimatedValue(float startValue = 0.0f);

    // TWEEN: moves from the current value to "target" in "seconds".
    void animateTo(float target, float seconds, Curve curve = EASE_OUT_CUBIC);

    // SPRING: from now on the value is pulled towards "target".
    // stiffness = how strong the pull is; damping = how quickly it calms down.
    void springTo(float target, float stiffness = 380.0f, float damping = 24.0f);

    // Jumps straight to a value (no animation), e.g. on first show.
    void snapTo(float value);

    // Moves the value on by "seconds". Call once per frame.
    void update(float seconds);

    float get() const;           // the value to draw with this frame
    float getTarget() const;
    bool isMoving() const;

private:
    enum Mode { RESTING, TWEENING, SPRINGING };

    float value;
    float target;

    // Tween state
    float startValue;
    float elapsed;
    float duration;
    Curve curve;

    // Spring state
    float velocity;
    float stiffness;
    float damping;

    Mode mode;
};
