#include "ui/widgets/Toggle.h"

#include "core/Theme.h"
#include "ui/widgets/UiDraw.h"

static const float SLIDE_SECONDS = 0.18f;   // how long the knob takes to cross

Toggle::Toggle()
    : Widget(),
      on(false),
      changed(false),
      knobPosition(0.0f)
{
}

void Toggle::setOn(bool isOn)
{
    on = isOn;
    if (on)
    {
        knobPosition.snapTo(1.0f);   // set from outside: jump there, no slide
    }
    else
    {
        knobPosition.snapTo(0.0f);
    }
}

bool Toggle::isOn() const
{
    return on;
}

bool Toggle::wasChanged() const
{
    return changed;
}

void Toggle::update()
{
    Widget::update();
    changed = false;

    if (clicked)
    {
        on = !on;
        changed = true;
    }

    // The knob slides (eased) towards the side that matches the state.
    float target = 0.0f;
    if (on)
    {
        target = 1.0f;
    }
    if (knobPosition.getTarget() != target)
    {
        knobPosition.animateTo(target, SLIDE_SECONDS);
    }
    knobPosition.update(GetFrameTime());
}

void Toggle::draw() const
{
    if (!visible)
    {
        return;
    }

    const Theme& theme = Theme::current();
    float opacity = 1.0f;
    if (!enabled)
    {
        opacity = 0.4f;
    }
    float position = knobPosition.get();   // 0 = off (left) ... 1 = on (right)

    // Colours chosen so the knob always stands out from its track, in both themes:
    //   ON : track in the primary colour (white on dark, black on light),
    //        knob in the page colour (black on dark, white on light);
    //   OFF: a quiet track, knob in the text colour.
    // While the knob slides, the colours blend from one state to the other.
    Color trackOff = toRaylib(theme.getBorder(), opacity);
    Color trackOn = toRaylib(theme.getPrimary(), opacity);
    Color knobOff = toRaylib(theme.getTextMain(), opacity);
    Color knobOn = toRaylib(theme.getBackground(), opacity);
    Color trackColour = UiDraw::mixColours(trackOff, trackOn, position);
    Color knobColour = UiDraw::mixColours(knobOff, knobOn, position);

    drawRoundedRect(bounds, bounds.height / 2.0f, trackColour);

    // Knob: a circle that moves from the left end to the right end.
    float radius = bounds.height / 2.0f - 3.0f;
    float leftX = bounds.x + 3.0f + radius;
    float rightX = bounds.x + bounds.width - 3.0f - radius;
    float knobX = leftX + (rightX - leftX) * position;
    DrawCircleV({ knobX, bounds.y + bounds.height / 2.0f }, radius, knobColour);
}
