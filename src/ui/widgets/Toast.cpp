#include "ui/widgets/Toast.h"

#include "core/Theme.h"
#include "ui/widgets/Easing.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"

static const float TOAST_HEIGHT = 44.0f;
static const float FADE_SECONDS = 0.25f;
static const float SLIDE_DISTANCE = 18.0f;   // the toast rises this far while it appears

Toast::Toast()
    : Widget(),
      message(""),
      action(""),
      secondsLeft(0.0f),
      totalSeconds(0.0f),
      showing(false)
{
}

void Toast::show(const std::string& messageText, const std::string& actionText, float seconds)
{
    message = messageText;
    action = actionText;
    totalSeconds = seconds;
    secondsLeft = seconds;
    showing = true;
}

void Toast::hide()
{
    showing = false;
}

bool Toast::isShowing() const
{
    return showing;
}

bool Toast::wasActionClicked() const
{
    return clicked;
}

Rectangle Toast::getBoxRect() const
{
    float margin = static_cast<float>(Theme::SPACE_L);

    // While appearing, the toast slides up from SLIDE_DISTANCE lower (eased).
    // The action's click area moves with it, so what you see is what you click.
    float shownFor = totalSeconds - secondsLeft;
    float rise = Easing::easeOutCubic(shownFor / FADE_SECONDS);
    float slide = (1.0f - rise) * SLIDE_DISTANCE;

    Rectangle box = { bounds.x + margin,
                      bounds.y + bounds.height - margin - TOAST_HEIGHT + slide,
                      bounds.width - margin * 2.0f,
                      TOAST_HEIGHT };
    return box;
}

Rectangle Toast::getActionRect() const
{
    Rectangle box = getBoxRect();
    float width = Fonts::measureWidth(action, Theme::FONT_BODY, true) + Theme::SPACE_L * 2.0f;
    Rectangle actionArea = { box.x + box.width - width, box.y, width, box.height };
    return actionArea;
}

// Only the action text is clickable, and only while the toast is showing.
bool Toast::hitTest(Vector2 point) const
{
    if (!showing || action.empty())
    {
        return false;
    }
    return CheckCollisionPointRec(point, getActionRect());
}

float Toast::getOpacity() const
{
    float shownFor = totalSeconds - secondsLeft;
    float opacity = 1.0f;

    if (shownFor < FADE_SECONDS)
    {
        opacity = shownFor / FADE_SECONDS;      // fading in
    }
    if (secondsLeft < FADE_SECONDS)
    {
        opacity = secondsLeft / FADE_SECONDS;   // fading out
    }
    if (opacity < 0.0f)
    {
        opacity = 0.0f;
    }
    return opacity;
}

void Toast::update()
{
    Widget::update();   // uses our hitTest(), so "clicked" means the action was clicked

    if (!showing)
    {
        return;
    }

    if (clicked)
    {
        showing = false;   // clicking the action also closes the toast
        return;
    }

    secondsLeft -= GetFrameTime();
    if (secondsLeft <= 0.0f)
    {
        showing = false;
    }
}

void Toast::draw() const
{
    if (!showing)
    {
        return;
    }

    const Theme& theme = Theme::current();
    float opacity = getOpacity();
    Rectangle box = getBoxRect();

    // A pill in the opposite colour of the theme (light on dark, dark on
    // light), so it stands out from the content in both themes.
    drawRoundedRect(box, box.height / 2.0f, toRaylib(theme.getTextMain(), opacity));

    float textY = box.y + (box.height - Theme::FONT_BODY) / 2.0f;
    float actionWidth = 0.0f;
    if (!action.empty())
    {
        Rectangle actionArea = getActionRect();
        actionWidth = actionArea.width;
        Color actionColour = toRaylib(theme.getAccent(), opacity);   // the brand orange marks the action
        Fonts::drawTextCentred(action, actionArea, Theme::FONT_BODY, actionColour, true);

        // Underline while hovered, to show it can be clicked.
        if (hovered)
        {
            float textWidth = Fonts::measureWidth(action, Theme::FONT_BODY, true);
            float lineX = actionArea.x + (actionArea.width - textWidth) / 2.0f;
            float lineY = textY + Theme::FONT_BODY + 2.0f;
            DrawLineEx({ lineX, lineY }, { lineX + textWidth, lineY }, 1.5f, actionColour);
        }
    }

    float maxTextWidth = box.width - Theme::SPACE_L * 2.0f - actionWidth;
    std::string shown = Fonts::fitText(message, maxTextWidth, Theme::FONT_BODY);
    Fonts::drawText(shown, box.x + Theme::SPACE_L + 4.0f, textY, Theme::FONT_BODY,
                    toRaylib(theme.getBackground(), opacity));
}
