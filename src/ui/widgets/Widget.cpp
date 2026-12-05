#include "ui/widgets/Widget.h"

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"

// Static members (shared by every widget).
int Widget::wantedCursor = MOUSE_CURSOR_DEFAULT;
int Widget::currentCursor = MOUSE_CURSOR_DEFAULT;
std::string Widget::tooltipText = "";
Vector2 Widget::tooltipPosition = { 0.0f, 0.0f };
bool Widget::clipActive = false;
Rectangle Widget::clipArea = { 0.0f, 0.0f, 0.0f, 0.0f };
bool Widget::layoutOverlayOn = false;
DynamicArray<Rectangle> Widget::frameWidgetBounds;

// A tooltip appears after the mouse has rested on a widget this long.
static const float TOOLTIP_DELAY_SECONDS = 0.6f;

Widget::Widget()
    : bounds({ 0.0f, 0.0f, 0.0f, 0.0f }),
      enabled(true),
      visible(true),
      hovered(false),
      pressed(false),
      clicked(false),
      tooltip(""),
      hoverSeconds(0.0f)
{
}

Widget::~Widget()
{
}

void Widget::setBounds(Rectangle newBounds)
{
    bounds = newBounds;
}

Rectangle Widget::getBounds() const
{
    return bounds;
}

void Widget::setEnabled(bool isEnabled)
{
    enabled = isEnabled;
}

bool Widget::isEnabled() const
{
    return enabled;
}

void Widget::setVisible(bool isVisible)
{
    visible = isVisible;
}

bool Widget::isVisible() const
{
    return visible;
}

void Widget::setTooltip(const std::string& text)
{
    tooltip = text;
}

bool Widget::isHovered() const
{
    return hovered;
}

bool Widget::isPressed() const
{
    return pressed;
}

bool Widget::wasClicked() const
{
    return clicked;
}

bool Widget::hitTest(Vector2 point) const
{
    return CheckCollisionPointRec(point, bounds);
}

int Widget::getHoverCursor() const
{
    return MOUSE_CURSOR_POINTING_HAND;
}

void Widget::requestCursor(int cursor)
{
    wantedCursor = cursor;
}

void Widget::update()
{
    clicked = false;

    // Remember where this widget is, for the F1 layout overlay.
    if (layoutOverlayOn && visible)
    {
        frameWidgetBounds.push_back(bounds);
    }

    // Hidden widgets ignore the mouse completely.
    if (!visible)
    {
        hovered = false;
        pressed = false;
        hoverSeconds = 0.0f;
        return;
    }

    Vector2 mouse = GetMousePosition();

    // Disabled widgets cannot be hovered or clicked, but they still show
    // their tooltip - often it explains WHY the control is disabled.
    if (!enabled)
    {
        hovered = false;
        pressed = false;
        bool mouseOver = hitTest(mouse);
        if (clipActive && !CheckCollisionPointRec(mouse, clipArea))
        {
            mouseOver = false;
        }
        if (mouseOver)
        {
            hoverSeconds += GetFrameTime();
            if (hoverSeconds >= TOOLTIP_DELAY_SECONDS && !tooltip.empty())
            {
                tooltipText = tooltip;
                tooltipPosition = mouse;
            }
        }
        else
        {
            hoverSeconds = 0.0f;
        }
        return;
    }

    hovered = hitTest(mouse);

    // Inside a scroll view, only the visible part counts.
    if (clipActive && !CheckCollisionPointRec(mouse, clipArea))
    {
        hovered = false;
    }

    if (hovered)
    {
        wantedCursor = getHoverCursor();

        hoverSeconds += GetFrameTime();
        if (hoverSeconds >= TOOLTIP_DELAY_SECONDS && !tooltip.empty())
        {
            tooltipText = tooltip;
            tooltipPosition = mouse;
        }
    }
    else
    {
        hoverSeconds = 0.0f;
    }

    // A click = the button goes down on the widget AND comes up on the widget.
    // (Pressing, moving away and releasing elsewhere cancels the click.)
    if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        pressed = true;
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        if (pressed && hovered)
        {
            clicked = true;
        }
        pressed = false;
    }
}

// ---------------------------------------------------------------------------
// Static helpers
// ---------------------------------------------------------------------------

Color Widget::toRaylib(const ThemeColour& colour)
{
    Color result = { colour.getRed(), colour.getGreen(), colour.getBlue(), colour.getAlpha() };
    return result;
}

Color Widget::toRaylib(const ThemeColour& colour, float opacity)
{
    Color result = toRaylib(colour);
    result.a = static_cast<unsigned char>(result.a * opacity);
    return result;
}

void Widget::drawRoundedRect(Rectangle area, float radius, Color colour)
{
    float shortestSide = area.width;
    if (area.height < shortestSide)
    {
        shortestSide = area.height;
    }
    if (shortestSide <= 0.0f)
    {
        return;
    }

    // raylib's roundness: 1.0 means "fully round on the shortest side".
    float roundness = (2.0f * radius) / shortestSide;
    if (roundness > 1.0f)
    {
        roundness = 1.0f;
    }
    DrawRectangleRounded(area, roundness, 12, colour);
}

void Widget::drawRoundedOutline(Rectangle area, float radius, float thickness, Color colour)
{
    float shortestSide = area.width;
    if (area.height < shortestSide)
    {
        shortestSide = area.height;
    }
    if (shortestSide <= 0.0f)
    {
        return;
    }

    float roundness = (2.0f * radius) / shortestSide;
    if (roundness > 1.0f)
    {
        roundness = 1.0f;
    }
    DrawRectangleRoundedLinesEx(area, roundness, 12, thickness, colour);
}

void Widget::beginFrame()
{
    wantedCursor = MOUSE_CURSOR_DEFAULT;
    tooltipText = "";
    clipActive = false;
    frameWidgetBounds.clear();
}

void Widget::endFrame()
{
    // Layout overlay: a thin outline around every widget of this frame.
    if (layoutOverlayOn)
    {
        for (std::size_t i = 0; i < frameWidgetBounds.size(); i++)
        {
            DrawRectangleLinesEx(frameWidgetBounds[i], 1.0f, Color{ 230, 60, 60, 200 });
        }
        Fonts::drawText("Layout overlay (F1)", 8.0f, 8.0f, Theme::FONT_CAPTION, Color{ 230, 60, 60, 255 }, true);
    }

    // Draw the tooltip last, so it appears on top of everything else.
    if (!tooltipText.empty())
    {
        const Theme& theme = Theme::current();
        int size = Theme::FONT_CAPTION;
        float padding = 6.0f;
        float width = Fonts::measureWidth(tooltipText, size) + padding * 2.0f;
        float height = size + padding * 2.0f;

        // Show it just below and to the right of the mouse, but keep it
        // inside the window.
        float x = tooltipPosition.x + 12.0f;
        float y = tooltipPosition.y + 18.0f;
        if (x + width > GetScreenWidth())
        {
            x = GetScreenWidth() - width - 4.0f;
        }
        if (y + height > GetScreenHeight())
        {
            y = tooltipPosition.y - height - 6.0f;
        }

        Rectangle box = { x, y, width, height };
        drawRoundedRect(box, 6.0f, toRaylib(theme.getTextMain()));
        Fonts::drawText(tooltipText, x + padding, y + padding, size, toRaylib(theme.getSurface()));
    }

    // Only tell the operating system when the cursor really changes.
    if (wantedCursor != currentCursor)
    {
        SetMouseCursor(wantedCursor);
        currentCursor = wantedCursor;
    }
}

void Widget::setInputClip(Rectangle area)
{
    clipActive = true;
    clipArea = area;
}

void Widget::clearInputClip()
{
    clipActive = false;
}

void Widget::setLayoutOverlay(bool showOverlay)
{
    layoutOverlayOn = showOverlay;
}

bool Widget::isLayoutOverlayOn()
{
    return layoutOverlayOn;
}
