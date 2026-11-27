#include "ui/widgets/Button.h"

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"

// Motion settings.
static const float HOVER_FADE_SECONDS = 0.15f;
static const float PRESSED_SCALE = 0.97f;

Button::Button()
    : Button("", PRIMARY)   // delegating constructor: reuse the one below
{
}

Button::Button(const std::string& buttonText, Style buttonStyle)
    : Widget(),             // constructor chaining: build the Widget part first
      text(buttonText),
      style(buttonStyle),
      hasIcon(false),
      icon(Icons::HOME),
      selected(false),
      hoverAmount(0.0f),
      pressScale(1.0f)
{
}

void Button::setText(const std::string& newText)
{
    text = newText;
}

std::string Button::getText() const
{
    return text;
}

void Button::setStyle(Style newStyle)
{
    style = newStyle;
}

void Button::setIcon(Icons::Type iconType)
{
    icon = iconType;
    hasIcon = true;
}

void Button::setSelected(bool isSelected)
{
    selected = isSelected;
}

bool Button::isSelected() const
{
    return selected;
}

void Button::update()
{
    Widget::update();   // hover, press and click detection - unchanged

    // Start a new animation only when the wanted value CHANGES
    // (starting it again every frame would keep restarting it).
    float wantedHover = 0.0f;
    if (hovered)
    {
        wantedHover = 1.0f;
    }
    if (hoverAmount.getTarget() != wantedHover)
    {
        hoverAmount.animateTo(wantedHover, HOVER_FADE_SECONDS);
    }

    float wantedScale = 1.0f;
    if (pressed)
    {
        wantedScale = PRESSED_SCALE;
    }
    if (pressScale.getTarget() != wantedScale)
    {
        pressScale.springTo(wantedScale);   // a spring gives a tiny bounce on release
    }

    float seconds = GetFrameTime();
    hoverAmount.update(seconds);
    pressScale.update(seconds);
}

void Button::draw() const
{
    if (!visible)
    {
        return;
    }

    const Theme& theme = Theme::current();

    // Disabled buttons are drawn see-through (40% opacity).
    float opacity = 1.0f;
    if (!enabled)
    {
        opacity = 0.4f;
    }
    float hover = hoverAmount.get();

    // The drawn shape is scaled around its centre while pressed; the click
    // area (bounds) stays the same.
    Rectangle shape = UiDraw::scaleAroundCentre(bounds, pressScale.get());

    // Step 1: choose the colours for this style and state.
    Color fill = BLANK;          // BLANK = fully transparent (no background)
    Color outline = BLANK;
    Color content = toRaylib(theme.getTextMain(), opacity);   // text and icon
    bool bold = true;
    float radius = shape.height / 2.0f;                       // pill shape by default
    Color hoverLayer = toRaylib(theme.getPrimarySoft(), opacity * hover);

    if (style == PRIMARY)
    {
        // Filled pill; it dims slightly towards the "pressed" colour on hover.
        fill = UiDraw::mixColours(toRaylib(theme.getPrimary(), opacity),
                                  toRaylib(theme.getPrimaryDark(), opacity), hover);
        content = toRaylib(theme.getOnPrimary(), opacity);
    }
    else if (style == SECONDARY)
    {
        // Outlined pill: a quiet border that gets stronger on hover.
        fill = hoverLayer;
        outline = UiDraw::mixColours(toRaylib(theme.getBorder(), opacity),
                                     toRaylib(theme.getTextMuted(), opacity), hover);
    }
    else if (style == TEXT || style == DANGER_TEXT)
    {
        radius = static_cast<float>(Theme::RADIUS_FIELD);
        fill = hoverLayer;
        if (style == DANGER_TEXT)
        {
            content = toRaylib(theme.getDanger(), opacity);
        }
    }
    else if (style == DANGER)
    {
        fill = UiDraw::fade(toRaylib(theme.getDanger(), opacity), 1.0f - 0.15f * hover);
        // White text on the pink fill reads well in both themes.
        content = toRaylib(ThemeColour(0xFF, 0xFF, 0xFF), opacity);
    }
    else if (style == CHIP)
    {
        bold = false;
        if (selected)
        {
            fill = toRaylib(theme.getPrimary(), opacity);
            content = toRaylib(theme.getOnPrimary(), opacity);
            bold = true;
        }
        else
        {
            fill = hoverLayer;
            outline = toRaylib(theme.getBorder(), opacity);
        }
    }
    else if (style == ICON)
    {
        // Icon buttons have no background until hovered (a soft circle).
        fill = hoverLayer;
    }

    // Step 2: background and outline.
    if (fill.a > 0)
    {
        drawRoundedRect(shape, radius, fill);
    }
    if (outline.a > 0)
    {
        drawRoundedOutline(shape, radius, 1.0f, outline);
    }

    // Step 3: icon and/or text, centred together inside the button.
    int fontSize = Theme::FONT_BODY;
    if (style == CHIP)
    {
        fontSize = Theme::FONT_META;
    }

    if (style == ICON)
    {
        float iconSize = shape.height * 0.55f;
        Vector2 centre = { shape.x + shape.width / 2.0f, shape.y + shape.height / 2.0f };
        Icons::draw(icon, centre, iconSize, content, selected);
        return;
    }

    float iconSize = fontSize * 1.2f;
    float gap = 6.0f;
    float textWidth = Fonts::measureWidth(text, fontSize, bold);
    float totalWidth = textWidth;
    if (hasIcon)
    {
        totalWidth = iconSize + gap + textWidth;
    }

    float startX = shape.x + (shape.width - totalWidth) / 2.0f;
    float centreY = shape.y + shape.height / 2.0f;

    if (hasIcon)
    {
        Icons::draw(icon, { startX + iconSize / 2.0f, centreY }, iconSize, content);
        startX += iconSize + gap;
    }
    Fonts::drawText(text, startX, centreY - fontSize / 2.0f, fontSize, content, bold);
}
