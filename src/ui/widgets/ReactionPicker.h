#pragma once

#include "models/ReactionSet.h"
#include "ui/widgets/AnimatedValue.h"
#include "ui/widgets/Widget.h"

// ReactionPicker is the row of the six reactions (feature M4 for messages,
// and story reactions): a raised pill with one round button per reaction.
//
// The chosen one (the viewer's current reaction) is shown with a ring.
// Clicking it again means "take my reaction back"; the caller decides that
// by comparing with the current one - the picker only reports the click.
//
// INHERITANCE: a Widget, so hover, click and the hand cursor are shared.
class ReactionPicker : public Widget
{
public:
    static const int BUTTON_SIZE = 40;

    ReactionPicker();

    // Width and height that the picker needs (for laying it out).
    static float getNeededWidth();
    static float getNeededHeight();

    void setCurrent(ReactionSet::Kind kind);   // the viewer's reaction (NONE = none)

    void update() override;
    void draw() const override;

    // The reaction clicked during this frame, or NONE.
    ReactionSet::Kind getPicked() const;

private:
    Rectangle slotRect(int index) const;

    ReactionSet::Kind current;
    ReactionSet::Kind picked;
    int hoveredSlot;
};
