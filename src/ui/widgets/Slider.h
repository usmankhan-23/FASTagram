#pragma once

#include "ui/widgets/Widget.h"

// Slider chooses a value between 0.0 and 1.0 by dragging a knob along a line
// (for example the strength of a picture filter, feature C4).
// Clicking anywhere on the line also jumps the knob there.
class Slider : public Widget
{
public:
    Slider();

    void setValue(float newValue);   // values outside 0..1 are limited to 0..1
    float getValue() const;

    // True during any frame in which the user moved the value.
    bool wasChanged() const;

    void update() override;
    void draw() const override;

private:
    float value;
    bool changed;
};
