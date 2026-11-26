#include "ui/widgets/Button.h"

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"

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
      selected(false)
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

    // Step 1: choose the colours for this style and state.
    Color fill = BLANK;          // BLANK = fully transparent (no background)
    Color outline = BLANK;
    Color content = toRaylib(theme.getPrimary(), opacity);   // text and icon
    bool bold = true;
    float radius = bounds.height / 2.0f;                     // pill shape by default

    if (style == PRIMARY)
    {
        fill = toRaylib(theme.getPrimary(), opacity);
        if (pressed || hovered)
        {
            fill = toRaylib(theme.getPrimaryDark(), opacity);
        }
        content = toRaylib(theme.getOnPrimary(), opacity);
    }
    else if (style == SECONDARY)
    {
        fill = toRaylib(theme.getSurface(), opacity);
        if (hovered)
        {
            fill = toRaylib(theme.getPrimarySoft(), opacity);
        }
        outline = toRaylib(theme.getPrimary(), opacity);
    }
    else if (style == TEXT)
    {
        radius = static_cast<float>(Theme::RADIUS_CARD);
        if (hovered)
        {
            fill = toRaylib(theme.getPrimarySoft(), opacity);
        }
    }
    else if (style == DANGER)
    {
        fill = toRaylib(theme.getDanger(), opacity);
        if (pressed || hovered)
        {
            fill = toRaylib(theme.getDanger(), opacity * 0.85f);
        }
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
        }
        else
        {
            fill = toRaylib(theme.getSurface(), opacity);
            if (hovered)
            {
                fill = toRaylib(theme.getPrimarySoft(), opacity);
            }
            outline = toRaylib(theme.getBorder(), opacity);
            content = toRaylib(theme.getTextMain(), opacity);
        }
    }
    else if (style == ICON)
    {
        content = toRaylib(theme.getTextMain(), opacity);
        if (selected)
        {
            content = toRaylib(theme.getPrimary(), opacity);
        }
        if (hovered)
        {
            fill = toRaylib(theme.getPrimarySoft(), opacity);
        }
    }

    // Step 2: background and outline.
    drawRoundedRect(bounds, radius, fill);
    if (outline.a > 0)
    {
        drawRoundedOutline(bounds, radius, 1.5f, outline);
    }

    // Step 3: icon and/or text, centred together inside the button.
    int fontSize = Theme::FONT_BODY;
    if (style == CHIP)
    {
        fontSize = Theme::FONT_CAPTION + 1;
    }

    if (style == ICON)
    {
        float iconSize = bounds.height * 0.55f;
        Vector2 centre = { bounds.x + bounds.width / 2.0f, bounds.y + bounds.height / 2.0f };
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

    float startX = bounds.x + (bounds.width - totalWidth) / 2.0f;
    float centreY = bounds.y + bounds.height / 2.0f;

    if (hasIcon)
    {
        Icons::draw(icon, { startX + iconSize / 2.0f, centreY }, iconSize, content);
        startX += iconSize + gap;
    }
    Fonts::drawText(text, startX, centreY - fontSize / 2.0f, fontSize, content, bold);
}
