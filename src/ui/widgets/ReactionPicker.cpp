#include "ui/widgets/ReactionPicker.h"

#include "core/Theme.h"
#include "ui/widgets/ReactionIcons.h"
#include "ui/widgets/UiDraw.h"

static const float GAP = 4.0f;
static const float EDGE = 6.0f;

ReactionPicker::ReactionPicker()
    : current(ReactionSet::NONE),
      picked(ReactionSet::NONE),
      hoveredSlot(-1)
{
}

float ReactionPicker::getNeededWidth()
{
    return EDGE * 2.0f + ReactionSet::KIND_COUNT * BUTTON_SIZE + (ReactionSet::KIND_COUNT - 1) * GAP;
}

float ReactionPicker::getNeededHeight()
{
    return EDGE * 2.0f + BUTTON_SIZE;
}

void ReactionPicker::setCurrent(ReactionSet::Kind kind)
{
    current = kind;
}

Rectangle ReactionPicker::slotRect(int index) const
{
    return { bounds.x + EDGE + index * (BUTTON_SIZE + GAP), bounds.y + EDGE, static_cast<float>(BUTTON_SIZE),
             static_cast<float>(BUTTON_SIZE) };
}

void ReactionPicker::update()
{
    Widget::update();
    picked = ReactionSet::NONE;
    hoveredSlot = -1;
    if (!visible || !enabled)
    {
        return;
    }
    Vector2 mouse = GetMousePosition();
    for (int i = 0; i < ReactionSet::KIND_COUNT; i++)
    {
        if (CheckCollisionPointRec(mouse, slotRect(i)))
        {
            hoveredSlot = i;
        }
    }
    if (clicked && hoveredSlot != -1)
    {
        picked = ReactionSet::kindFromIndex(hoveredSlot);
    }
}

void ReactionPicker::draw() const
{
    if (!visible)
    {
        return;
    }
    const Theme& theme = Theme::current();
    UiDraw::raisedCard(bounds, bounds.height / 2.0f);
    for (int i = 0; i < ReactionSet::KIND_COUNT; i++)
    {
        Rectangle slot = slotRect(i);
        Vector2 centre = { slot.x + slot.width / 2.0f, slot.y + slot.height / 2.0f };
        ReactionSet::Kind kind = ReactionSet::kindFromIndex(i);
        if (kind == current)
        {
            DrawCircleV(centre, slot.width / 2.0f, toRaylib(theme.getPrimarySoft()));
            DrawRing(centre, slot.width / 2.0f - 2.0f, slot.width / 2.0f, 0.0f, 360.0f, 32, toRaylib(theme.getLink()));
        }
        float size = slot.width * (i == hoveredSlot ? 0.78f : 0.66f);   // grows a little on hover
        ReactionIcons::draw(kind, centre, size);
    }
}

ReactionSet::Kind ReactionPicker::getPicked() const
{
    return picked;
}
