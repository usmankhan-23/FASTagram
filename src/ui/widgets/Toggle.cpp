#include "ui/widgets/Toggle.h"

#include "core/Theme.h"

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
        knobPosition = 1.0f;
    }
    else
    {
        knobPosition = 0.0f;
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

    // Slide the knob a little towards its target every frame
    // (it takes about 0.15 seconds to cross).
    float target = 0.0f;
    if (on)
    {
        target = 1.0f;
    }
    float step = GetFrameTime() * 7.0f;
    if (knobPosition < target)
    {
        knobPosition += step;
        if (knobPosition > target)
        {
            knobPosition = target;
        }
    }
    else if (knobPosition > target)
    {
        knobPosition -= step;
        if (knobPosition < target)
        {
            knobPosition = target;
        }
    }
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

    // Track: a pill, green when on and border-coloured when off.
    Color trackColour = toRaylib(theme.getBorder(), opacity);
    if (on)
    {
        trackColour = toRaylib(theme.getPrimary(), opacity);
    }
    drawRoundedRect(bounds, bounds.height / 2.0f, trackColour);

    // Knob: a circle that moves from the left end to the right end.
    float radius = bounds.height / 2.0f - 3.0f;
    float leftX = bounds.x + 3.0f + radius;
    float rightX = bounds.x + bounds.width - 3.0f - radius;
    float knobX = leftX + (rightX - leftX) * knobPosition;
    Vector2 knobCentre = { knobX, bounds.y + bounds.height / 2.0f };

    // The knob is white in light mode. In dark mode the surface colour is
    // dark, so the light text colour is used to keep the knob visible.
    Color knobColour = toRaylib(theme.getSurface(), opacity);
    if (Theme::isDarkMode())
    {
        knobColour = toRaylib(theme.getTextMain(), opacity);
    }

    DrawCircleV({ knobCentre.x, knobCentre.y + 1.0f }, radius, toRaylib(theme.getOverlay(), 0.5f)); // shadow
    DrawCircleV(knobCentre, radius, knobColour);
}
