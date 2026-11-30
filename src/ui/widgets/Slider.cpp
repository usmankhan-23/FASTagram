#include "ui/widgets/Slider.h"

#include "core/Theme.h"

static const float KNOB_RADIUS = 8.0f;
static const float KNOB_RADIUS_ACTIVE = 10.0f;   // while hovered or dragged
static const float GROW_SECONDS = 0.12f;

Slider::Slider()
    : Widget(),
      value(0.5f),
      changed(false),
      knobRadius(KNOB_RADIUS)
{
}

void Slider::setValue(float newValue)
{
    if (newValue < 0.0f)
    {
        newValue = 0.0f;
    }
    if (newValue > 1.0f)
    {
        newValue = 1.0f;
    }
    value = newValue;
}

float Slider::getValue() const
{
    return value;
}

bool Slider::wasChanged() const
{
    return changed;
}

void Slider::update()
{
    Widget::update();
    changed = false;

    // "pressed" (from Widget) stays true while the mouse button is held down
    // after pressing on the slider - even if the mouse moves off it.
    // That is what makes dragging work.
    if (pressed)
    {
        float mouseX = GetMousePosition().x;
        float newValue = (mouseX - bounds.x) / bounds.width;
        float oldValue = value;
        setValue(newValue);
        if (value != oldValue)
        {
            changed = true;
        }
    }

    // The knob grows a little (eased) while it can be grabbed.
    float targetRadius = KNOB_RADIUS;
    if (enabled && (hovered || pressed))
    {
        targetRadius = KNOB_RADIUS_ACTIVE;
    }
    if (knobRadius.getTarget() != targetRadius)
    {
        knobRadius.animateTo(targetRadius, GROW_SECONDS);
    }
    knobRadius.update(GetFrameTime());
}

void Slider::draw() const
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
    float centreY = bounds.y + bounds.height / 2.0f;
    float trackHeight = 4.0f;
    float knobX = bounds.x + bounds.width * value;

    // Full track (quiet), then the chosen part in the primary colour
    // (white on dark, black on light) on top of it.
    Rectangle track = { bounds.x, centreY - trackHeight / 2.0f, bounds.width, trackHeight };
    drawRoundedRect(track, trackHeight / 2.0f, toRaylib(theme.getBorder(), opacity));

    Rectangle filled = { bounds.x, centreY - trackHeight / 2.0f, knobX - bounds.x, trackHeight };
    drawRoundedRect(filled, trackHeight / 2.0f, toRaylib(theme.getPrimary(), opacity));

    // Knob: a solid circle in the primary colour with a thin ring in the page
    // colour, so it stays visible where it sits on the filled part.
    float radius = knobRadius.get();
    DrawCircleV({ knobX, centreY }, radius + 1.5f, toRaylib(theme.getBackground(), opacity));
    DrawCircleV({ knobX, centreY }, radius, toRaylib(theme.getPrimary(), opacity));
}
