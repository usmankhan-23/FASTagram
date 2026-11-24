#include "ui/widgets/Slider.h"

#include "core/Theme.h"

Slider::Slider()
    : Widget(),
      value(0.5f),
      changed(false)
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
}

void Slider::draw() const
{
    if (!visible)
    {
        return;
    }

    const Theme& theme = Theme::current();
    float centreY = bounds.y + bounds.height / 2.0f;
    float trackHeight = 4.0f;
    float knobX = bounds.x + bounds.width * value;

    // Full track (grey), then the chosen part (green) on top of it.
    Rectangle track = { bounds.x, centreY - trackHeight / 2.0f, bounds.width, trackHeight };
    drawRoundedRect(track, trackHeight / 2.0f, toRaylib(theme.getBorder()));

    Rectangle filled = { bounds.x, centreY - trackHeight / 2.0f, knobX - bounds.x, trackHeight };
    drawRoundedRect(filled, trackHeight / 2.0f, toRaylib(theme.getPrimary()));

    // Knob: bigger while hovered or dragged, so it feels "grabbable".
    float radius = 8.0f;
    if (hovered || pressed)
    {
        radius = 10.0f;
    }
    DrawCircleV({ knobX, centreY }, radius, toRaylib(theme.getPrimary()));
    DrawCircleV({ knobX, centreY }, radius - 3.0f, toRaylib(theme.getSurface()));
}
