#include "ui/widgets/ScrollView.h"

#include <cmath>

#include "core/Theme.h"

// How many pixels one notch of the mouse wheel scrolls (unchanged).
static const float WHEEL_STEP = 48.0f;

// SMOOTH SCROLLING: the wheel moves a TARGET offset at once; the offset that
// is drawn glides towards it. Each frame it closes this share of the gap per
// second (exponential smoothing), so it starts fast and settles gently - the
// same at any frame rate. Dragging the scrollbar and scrollToTop/Bottom jump
// straight to the new position, as before.
static const float SMOOTHING_PER_SECOND = 14.0f;
static const float SCROLLBAR_WIDTH = 6.0f;

ScrollView::ScrollView()
    : Widget(),
      contentHeight(0.0f),
      offset(0.0f),
      targetOffset(0.0f),
      draggingThumb(false),
      dragStartMouseY(0.0f),
      dragStartOffset(0.0f)
{
}

void ScrollView::setContentHeight(float height)
{
    contentHeight = height;
    limitOffset();
}

float ScrollView::getContentTop() const
{
    return bounds.y - offset;
}

float ScrollView::getOffset() const
{
    return offset;
}

void ScrollView::scrollToTop()
{
    offset = 0.0f;
    targetOffset = 0.0f;
}

void ScrollView::scrollToBottom()
{
    offset = getMaxOffset();
    targetOffset = offset;
}

int ScrollView::getHoverCursor() const
{
    return MOUSE_CURSOR_DEFAULT;
}

float ScrollView::getMaxOffset() const
{
    float maxOffset = contentHeight - bounds.height;
    if (maxOffset < 0.0f)
    {
        maxOffset = 0.0f;   // content is shorter than the view: nothing to scroll
    }
    return maxOffset;
}

void ScrollView::limitOffset()
{
    // Both the drawn offset and the target stay inside the same limits as before.
    float maxOffset = getMaxOffset();
    if (offset > maxOffset)
    {
        offset = maxOffset;
    }
    if (offset < 0.0f)
    {
        offset = 0.0f;
    }
    if (targetOffset > maxOffset)
    {
        targetOffset = maxOffset;
    }
    if (targetOffset < 0.0f)
    {
        targetOffset = 0.0f;
    }
}

Rectangle ScrollView::getThumbRect() const
{
    // The thumb's height shows how much of the content is visible, and its
    // position shows how far down we are.
    float visibleFraction = bounds.height / contentHeight;
    float thumbHeight = bounds.height * visibleFraction;
    if (thumbHeight < 24.0f)
    {
        thumbHeight = 24.0f;
    }

    float scrollFraction = 0.0f;
    if (getMaxOffset() > 0.0f)
    {
        scrollFraction = offset / getMaxOffset();
    }
    float thumbY = bounds.y + (bounds.height - thumbHeight) * scrollFraction;

    Rectangle thumb = { bounds.x + bounds.width - SCROLLBAR_WIDTH - 3.0f, thumbY,
                        SCROLLBAR_WIDTH, thumbHeight };
    return thumb;
}

void ScrollView::update()
{
    Widget::update();

    // Mouse wheel: only when the mouse is over this scroll view.
    if (hovered)
    {
        float wheel = GetMouseWheelMove();
        targetOffset -= wheel * WHEEL_STEP;
    }

    // Dragging the scrollbar thumb.
    if (getMaxOffset() > 0.0f)
    {
        Vector2 mouse = GetMousePosition();
        Rectangle thumb = getThumbRect();
        Rectangle grabArea = { thumb.x - 6.0f, thumb.y, thumb.width + 12.0f, thumb.height };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, grabArea))
        {
            draggingThumb = true;
            dragStartMouseY = mouse.y;
            dragStartOffset = targetOffset;
        }
        if (draggingThumb)
        {
            // Moving the thumb by the free track length = scrolling the whole content.
            float trackSpace = bounds.height - thumb.height;
            if (trackSpace > 0.0f)
            {
                float moved = mouse.y - dragStartMouseY;
                targetOffset = dragStartOffset + moved / trackSpace * getMaxOffset();
                offset = targetOffset;   // the thumb follows the mouse exactly
            }
        }
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        draggingThumb = false;
    }

    limitOffset();

    // Glide the drawn offset towards the target (see SMOOTHING_PER_SECOND).
    float share = 1.0f - std::exp(-SMOOTHING_PER_SECOND * GetFrameTime());
    offset += (targetOffset - offset) * share;
    if (std::fabs(targetOffset - offset) < 0.5f)
    {
        offset = targetOffset;   // close enough: stop exactly on the target
    }
}

void ScrollView::beginInput() const
{
    setInputClip(bounds);
}

void ScrollView::endInput() const
{
    clearInputClip();
}

void ScrollView::beginDraw() const
{
    // Scissor mode: raylib only draws pixels inside this rectangle.
    BeginScissorMode(static_cast<int>(bounds.x), static_cast<int>(bounds.y),
                     static_cast<int>(bounds.width), static_cast<int>(bounds.height));
}

void ScrollView::endDraw() const
{
    EndScissorMode();
}

void ScrollView::draw() const
{
    // Only show a scrollbar if there is something to scroll.
    if (!visible || getMaxOffset() <= 0.0f)
    {
        return;
    }

    const Theme& theme = Theme::current();
    Rectangle thumb = getThumbRect();

    float opacity = 0.45f;
    if (hovered || draggingThumb)
    {
        opacity = 0.8f;
    }
    drawRoundedRect(thumb, SCROLLBAR_WIDTH / 2.0f, toRaylib(theme.getTextFaint(), opacity));
}
