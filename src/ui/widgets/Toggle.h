#pragma once

#include "ui/widgets/Widget.h"

// Toggle is an on/off switch (for example "Dark theme" or "Private account").
// Clicking it flips its state. The knob slides smoothly to its new side.
class Toggle : public Widget
{
public:
    Toggle();

    // Sets the state directly (the knob jumps there without sliding).
    void setOn(bool isOn);
    bool isOn() const;

    // True during the frame in which the user flipped the switch.
    bool wasChanged() const;

    void update() override;
    void draw() const override;

private:
    bool on;
    bool changed;
    float knobPosition;   // 0.0 = fully left (off), 1.0 = fully right (on)
};
