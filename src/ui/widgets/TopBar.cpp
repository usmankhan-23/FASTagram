#include "ui/widgets/TopBar.h"

#include "core/Theme.h"
#include "ui/widgets/AppMark.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"

static const float ICON_BUTTON_SIZE = 40.0f;
static const float TEXT_BUTTON_HEIGHT = 32.0f;

TopBar::TopBar()
    : Widget(),
      title(""),
      showBack(false),
      showLogo(false),
      backButton("", Button::ICON),
      clickedAction(-1)
{
    backButton.setIcon(Icons::BACK);
    backButton.setTooltip("Back (Esc)");

    for (int i = 0; i < MAX_ACTIONS; i++)
    {
        iconActions[i] = Button("", Button::ICON);
        textActions[i] = Button("", Button::TEXT);
        slotUsed[i] = false;
        slotIsText[i] = false;
    }
}

void TopBar::setTitle(const std::string& newTitle)
{
    title = newTitle;
}

void TopBar::setShowBack(bool show)
{
    showBack = show;
}

void TopBar::setShowLogo(bool show)
{
    showLogo = show;
}

void TopBar::clearActions()
{
    for (int i = 0; i < MAX_ACTIONS; i++)
    {
        slotUsed[i] = false;
    }
}

void TopBar::setIconAction(int slot, Icons::Type icon, const std::string& tooltipText)
{
    if (slot < 0 || slot >= MAX_ACTIONS)
    {
        return;
    }
    iconActions[slot].setIcon(icon);
    iconActions[slot].setTooltip(tooltipText);
    slotUsed[slot] = true;
    slotIsText[slot] = false;
}

void TopBar::setTextAction(int slot, const std::string& text)
{
    if (slot < 0 || slot >= MAX_ACTIONS)
    {
        return;
    }
    textActions[slot].setText(text);
    slotUsed[slot] = true;
    slotIsText[slot] = true;
}

bool TopBar::wasBackClicked() const
{
    return showBack && backButton.wasClicked();
}

int TopBar::getClickedAction() const
{
    return clickedAction;
}

void TopBar::layoutButtons()
{
    float centreY = bounds.y + bounds.height / 2.0f;
    backButton.setBounds({ bounds.x + Theme::SPACE_XS, centreY - ICON_BUTTON_SIZE / 2.0f,
                           ICON_BUTTON_SIZE, ICON_BUTTON_SIZE });

    // Actions are placed from the right edge towards the left.
    float rightEdge = bounds.x + bounds.width - Theme::SPACE_XS;
    for (int i = 0; i < MAX_ACTIONS; i++)
    {
        if (!slotUsed[i])
        {
            continue;
        }
        if (slotIsText[i])
        {
            float width = Fonts::measureWidth(textActions[i].getText(), Theme::FONT_BODY, true) + 20.0f;
            rightEdge -= width;
            textActions[i].setBounds({ rightEdge, centreY - TEXT_BUTTON_HEIGHT / 2.0f,
                                       width, TEXT_BUTTON_HEIGHT });
        }
        else
        {
            rightEdge -= ICON_BUTTON_SIZE;
            iconActions[i].setBounds({ rightEdge, centreY - ICON_BUTTON_SIZE / 2.0f,
                                       ICON_BUTTON_SIZE, ICON_BUTTON_SIZE });
        }
        rightEdge -= Theme::SPACE_XS;
    }
}

void TopBar::update()
{
    clickedAction = -1;
    layoutButtons();

    if (showBack)
    {
        backButton.update();
    }

    for (int i = 0; i < MAX_ACTIONS; i++)
    {
        if (!slotUsed[i])
        {
            continue;
        }

        // Update the button that is used in this slot (icon or text).
        if (slotIsText[i])
        {
            textActions[i].update();
            if (textActions[i].wasClicked())
            {
                clickedAction = i;
            }
        }
        else
        {
            iconActions[i].update();
            if (iconActions[i].wasClicked())
            {
                clickedAction = i;
            }
        }
    }
}

void TopBar::draw() const
{
    const Theme& theme = Theme::current();

    // Same colour as the page, with a hairline along the bottom edge.
    DrawRectangleRec(bounds, toRaylib(theme.getBackground()));
    UiDraw::hairline(bounds.x, bounds.y + bounds.height - 1.0f, bounds.width);

    float textX = bounds.x + Theme::SPACE_L;
    if (showBack)
    {
        backButton.draw();
        textX = bounds.x + ICON_BUTTON_SIZE + Theme::SPACE_S;
    }

    float centreY = bounds.y + bounds.height / 2.0f;
    if (showLogo)
    {
        // App mark + the word "FASTagram".
        AppMark::draw({ textX + 13.0f, centreY }, 26.0f);
        Fonts::drawTitle("FASTagram", textX + 32.0f, centreY - Theme::FONT_TITLE / 2.0f - 1.0f,
                         Theme::FONT_TITLE + 2, toRaylib(theme.getTextMain()));
    }
    else
    {
        // Leave room for the actions on the right so a long title never overlaps them.
        // Screen titles: Inter Bold, 20 px.
        float maxWidth = bounds.width - (textX - bounds.x) - 110.0f;
        std::string shown = title;
        if (Fonts::measureTitleWidth(shown, Theme::FONT_TITLE) > maxWidth)
        {
            // Shorten with "..." until it fits (measured in the title font).
            while (!shown.empty() && Fonts::measureTitleWidth(shown + "...", Theme::FONT_TITLE) > maxWidth)
            {
                shown.pop_back();
            }
            shown += "...";
        }
        Fonts::drawTitle(shown, textX, centreY - Theme::FONT_TITLE / 2.0f - 1.0f, Theme::FONT_TITLE,
                         toRaylib(theme.getTextMain()));
    }

    for (int i = 0; i < MAX_ACTIONS; i++)
    {
        if (!slotUsed[i])
        {
            continue;
        }
        if (slotIsText[i])
        {
            textActions[i].draw();
        }
        else
        {
            iconActions[i].draw();
        }
    }
}
