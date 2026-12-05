#include "ui/widgets/StoryRow.h"

#include <cmath>

#include "core/Theme.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/UiDraw.h"

static const float CIRCLE_SIZE = 64.0f;
static const float SLOT_WIDTH = 78.0f;
static const float EDGE = 12.0f;
static const float BADGE_SIZE = 22.0f;

StoryRow::StoryRow()
    : offset(0.0f),
      dragging(false),
      dragStartX(0.0f),
      dragStartOffset(0.0f),
      dragMoved(false),
      hoveredIndex(-1),
      clickedAccount(-1),
      addClicked(false),
      ringTurn(0.0f),
      clipArea({ 0.0f, 0.0f, 0.0f, 0.0f }),
      hasClipArea(false)
{
}

void StoryRow::setClipArea(Rectangle area)
{
    clipArea = area;
    hasClipArea = true;
}

void StoryRow::clear()
{
    accountIds.clear();
    names.clear();
    avatars.clear();
    hasStory.clear();
    unseen.clear();
}

void StoryRow::addEntry(int accountId, const std::string& name, const std::string& avatarImage, bool story,
                        bool notSeen)
{
    accountIds.push_back(accountId);
    names.push_back(name);
    avatars.push_back(avatarImage);
    hasStory.push_back(story);
    unseen.push_back(notSeen);
}

Rectangle StoryRow::circleRect(std::size_t index) const
{
    float x = bounds.x + EDGE + index * SLOT_WIDTH - offset + (SLOT_WIDTH - CIRCLE_SIZE) / 2.0f;
    return { x, bounds.y + 8.0f, CIRCLE_SIZE, CIRCLE_SIZE };
}

Rectangle StoryRow::addBadgeRect() const
{
    Rectangle mine = circleRect(0);
    return { mine.x + mine.width - BADGE_SIZE + 2.0f, mine.y + mine.height - BADGE_SIZE + 2.0f, BADGE_SIZE,
             BADGE_SIZE };
}

float StoryRow::getContentWidth() const
{
    return EDGE * 2.0f + accountIds.size() * SLOT_WIDTH;
}

void StoryRow::limitOffset()
{
    float maxOffset = getContentWidth() - bounds.width;
    if (maxOffset < 0.0f) maxOffset = 0.0f;
    if (offset > maxOffset) offset = maxOffset;
    if (offset < 0.0f) offset = 0.0f;
}

void StoryRow::update()
{
    Widget::update();
    clickedAccount = -1;
    addClicked = false;
    hoveredIndex = -1;
    ringTurn += GetFrameTime() * 40.0f;
    if (ringTurn > 360.0f) ringTurn -= 360.0f;
    if (!visible)
    {
        return;
    }

    Vector2 mouse = GetMousePosition();
    // Sideways scrolling: a horizontal wheel/touchpad, or Shift + wheel.
    if (hovered)
    {
        Vector2 wheel = GetMouseWheelMoveV();
        float sideways = wheel.x;
        if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT))
        {
            sideways += wheel.y;
        }
        offset -= sideways * 40.0f;
    }
    // Dragging with the mouse also scrolls it.
    if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        dragging = true;
        dragMoved = false;
        dragStartX = mouse.x;
        dragStartOffset = offset;
    }
    if (dragging)
    {
        float moved = mouse.x - dragStartX;
        if (std::fabs(moved) > 6.0f)
        {
            dragMoved = true;
        }
        offset = dragStartOffset - moved;
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            dragging = false;
        }
    }
    limitOffset();

    for (std::size_t i = 0; i < accountIds.size(); i++)
    {
        Rectangle slot = circleRect(i);
        slot.height += 22.0f;   // the name below counts too
        if (hovered && CheckCollisionPointRec(mouse, slot))
        {
            hoveredIndex = static_cast<int>(i);
        }
    }
    if (clicked && !dragMoved && hoveredIndex != -1)
    {
        if (hoveredIndex == 0 && (!hasStory[0] || CheckCollisionPointRec(mouse, addBadgeRect())))
        {
            addClicked = true;   // "+" (or your circle while you have no story)
        }
        else
        {
            clickedAccount = accountIds[hoveredIndex];
        }
    }
}

void StoryRow::draw() const
{
    if (!visible)
    {
        return;
    }
    const Theme& theme = Theme::current();
    // Clip to the row, and to the visible area around it.
    Rectangle clip = bounds;
    if (hasClipArea)
    {
        clip = GetCollisionRec(bounds, clipArea);
    }
    if (clip.width <= 0.0f || clip.height <= 0.0f)
    {
        return;   // scrolled out of sight
    }
    BeginScissorMode(static_cast<int>(clip.x), static_cast<int>(clip.y), static_cast<int>(clip.width),
                     static_cast<int>(clip.height));
    // The brand mark's colours make the "new story" ring.
    Color ringColours[3] = { toRaylib(theme.getMarkStem()), toRaylib(theme.getMarkTop()),
                             toRaylib(theme.getMarkMiddle()) };
    for (std::size_t i = 0; i < accountIds.size(); i++)
    {
        Rectangle circle = circleRect(i);
        if (circle.x + circle.width < bounds.x - SLOT_WIDTH || circle.x > bounds.x + bounds.width)
        {
            continue;
        }
        Vector2 centre = { circle.x + circle.width / 2.0f, circle.y + circle.height / 2.0f };
        float radius = circle.width / 2.0f;
        if (hasStory[i] && unseen[i])
        {
            UiDraw::gradientRing(centre, radius - 3.0f, radius, ringColours, 3, ringTurn, 1.0f);
        }
        else if (hasStory[i])
        {
            DrawRing(centre, radius - 1.5f, radius, 0.0f, 360.0f, 48, toRaylib(theme.getBorder()));
        }
        float inset = 5.0f;
        Avatar avatar(names[i]);
        avatar.setImage(avatars[i]);
        avatar.setBounds({ circle.x + inset, circle.y + inset, circle.width - inset * 2.0f,
                           circle.height - inset * 2.0f });
        avatar.draw();
        if (static_cast<int>(i) == hoveredIndex)
        {
            DrawCircleV(centre, radius - inset, toRaylib(theme.getOverlay(), 0.12f));
        }

        // Your own circle has a "+" badge to add a story.
        if (i == 0)
        {
            Rectangle badge = addBadgeRect();
            Vector2 badgeCentre = { badge.x + badge.width / 2.0f, badge.y + badge.height / 2.0f };
            DrawCircleV(badgeCentre, badge.width / 2.0f + 2.0f, toRaylib(theme.getBackground()));
            DrawCircleV(badgeCentre, badge.width / 2.0f, toRaylib(theme.getLink()));
            Icons::draw(Icons::PLUS, badgeCentre, 12.0f, WHITE);
        }

        std::string label = i == 0 ? "Your story" : names[i];
        Color labelColour = toRaylib(hasStory[i] && unseen[i] ? theme.getTextMain() : theme.getTextMuted());
        Fonts::drawTextCentred(Fonts::fitText(label, SLOT_WIDTH - 6.0f, Theme::FONT_FINE),
                               { circle.x - (SLOT_WIDTH - CIRCLE_SIZE) / 2.0f, circle.y + circle.height + 4.0f,
                                 SLOT_WIDTH, 14.0f },
                               Theme::FONT_FINE, labelColour);
    }
    EndScissorMode();
}

int StoryRow::getClickedAccount() const
{
    return clickedAccount;
}

bool StoryRow::wasAddClicked() const
{
    return addClicked;
}
