#include "ui/widgets/BottomBar.h"

#include <string>

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"

// Motion settings.
static const float ICON_FADE_SECONDS = 0.18f;
static const float INDICATOR_SECONDS = 0.28f;
static const float PRESSED_ICON_SCALE = 0.88f;
static const float ICON_SIZE = 26.0f;
static const float BUTTON_SIZE = 44.0f;

BottomBar::BottomBar()
    : Widget(),
      activeTab(0),
      clickedTab(-1),
      unreadCount(0),
      indicatorX(0.0f),
      badgeScale(1.0f),
      indicatorPlaced(false)
{
    // The order here is the order of the tabs on screen.
    Icons::Type icons[TAB_COUNT] = { Icons::HOME, Icons::SEARCH, Icons::PLUS, Icons::BELL, Icons::USER };
    const char* names[TAB_COUNT] = { "Home", "Explore", "New post (Ctrl+N)", "Notifications", "Profile" };

    for (int i = 0; i < TAB_COUNT; i++)
    {
        tabIcons[i] = icons[i];
        tabButtons[i] = Button("", Button::ICON);
        tabButtons[i].setIcon(icons[i]);
        tabButtons[i].setTooltip(names[i]);
        activeAmount[i].snapTo(0.0f);
        iconScale[i].snapTo(1.0f);
    }
    activeAmount[0].snapTo(1.0f);
}

void BottomBar::setActiveTab(int tabIndex)
{
    activeTab = tabIndex;
}

void BottomBar::setUnreadCount(int count)
{
    // A NEW notification (the count went up): bounce the badge. It starts
    // small and a springy AnimatedValue pulls it to full size, overshooting a bit.
    if (count > unreadCount)
    {
        badgeScale.snapTo(0.4f);
        badgeScale.springTo(1.0f, 520.0f, 16.0f);
    }
    unreadCount = count;
}

int BottomBar::getClickedTab() const
{
    return clickedTab;
}

void BottomBar::update()
{
    clickedTab = -1;
    float seconds = GetFrameTime();

    // Five equal slots across the bar, each with a 44 x 44 button in the middle.
    float slotWidth = bounds.width / TAB_COUNT;
    for (int i = 0; i < TAB_COUNT; i++)
    {
        float x = bounds.x + slotWidth * i + (slotWidth - BUTTON_SIZE) / 2.0f;
        float y = bounds.y + (bounds.height - BUTTON_SIZE) / 2.0f - 2.0f;
        tabButtons[i].setBounds({ x, y, BUTTON_SIZE, BUTTON_SIZE });
        tabButtons[i].setSelected(i == activeTab);
        tabButtons[i].update();

        if (tabButtons[i].wasClicked())
        {
            clickedTab = i;
        }

        // Filled/outline fade for the active tab.
        float wantedActive = 0.0f;
        if (i == activeTab)
        {
            wantedActive = 1.0f;
        }
        if (activeAmount[i].getTarget() != wantedActive)
        {
            activeAmount[i].animateTo(wantedActive, ICON_FADE_SECONDS);
        }

        // Press: the icon shrinks, and springs back when released.
        float wantedScale = 1.0f;
        if (tabButtons[i].isPressed())
        {
            wantedScale = PRESSED_ICON_SCALE;
        }
        if (iconScale[i].getTarget() != wantedScale)
        {
            iconScale[i].springTo(wantedScale);
        }

        activeAmount[i].update(seconds);
        iconScale[i].update(seconds);
    }

    // The line under the active tab slides to its new place.
    float wantedX = bounds.x + slotWidth * activeTab + slotWidth / 2.0f;
    if (!indicatorPlaced)
    {
        indicatorX.snapTo(wantedX);   // first frame: no slide from nowhere
        indicatorPlaced = true;
    }
    else if (indicatorX.getTarget() != wantedX)
    {
        indicatorX.animateTo(wantedX, INDICATOR_SECONDS, AnimatedValue::EASE_OUT_CUBIC);
    }
    indicatorX.update(seconds);
    badgeScale.update(seconds);
}

void BottomBar::draw() const
{
    const Theme& theme = Theme::current();

    // Same colour as the page, with a hairline along the top edge.
    DrawRectangleRec(bounds, toRaylib(theme.getBackground()));
    UiDraw::hairline(bounds.x, bounds.y, bounds.width);

    Color iconColour = toRaylib(theme.getTextMain());
    for (int i = 0; i < TAB_COUNT; i++)
    {
        Rectangle area = tabButtons[i].getBounds();
        Vector2 centre = { area.x + area.width / 2.0f, area.y + area.height / 2.0f };

        // A soft circle while hovered.
        if (tabButtons[i].isHovered())
        {
            DrawCircleV(centre, BUTTON_SIZE / 2.0f, toRaylib(theme.getPrimarySoft()));
        }

        // The outline icon fades out while the filled one fades in.
        float size = ICON_SIZE * iconScale[i].get();
        float filled = activeAmount[i].get();
        if (filled < 1.0f)
        {
            Icons::draw(tabIcons[i], centre, size, UiDraw::fade(iconColour, 1.0f - filled), false);
        }
        if (filled > 0.0f)
        {
            Icons::draw(tabIcons[i], centre, size, UiDraw::fade(iconColour, filled), true);
        }
    }

    // The sliding line under the active tab.
    float lineY = bounds.y + bounds.height - 9.0f;
    Rectangle line = { indicatorX.get() - 10.0f, lineY, 20.0f, 3.0f };
    drawRoundedRect(line, 1.5f, iconColour);

    // F6: a pink badge with the unread count at the top right of the bell.
    if (unreadCount > 0)
    {
        std::string text = std::to_string(unreadCount);
        if (unreadCount > 9)
        {
            text = "9+";
        }
        Rectangle bell = tabButtons[BELL_TAB].getBounds();
        float badgeWidth = Fonts::measureWidth(text, Theme::FONT_FINE, true) + 10.0f;
        if (badgeWidth < 18.0f)
        {
            badgeWidth = 18.0f;
        }
        Rectangle badge = { bell.x + bell.width - badgeWidth + 1.0f, bell.y + 3.0f, badgeWidth, 18.0f };
        badge = UiDraw::scaleAroundCentre(badge, badgeScale.get());
        // A ring in the bar's colour separates the badge from the bell icon.
        drawRoundedRect({ badge.x - 2.0f, badge.y - 2.0f, badge.width + 4.0f, badge.height + 4.0f },
                        badge.height / 2.0f + 2.0f, toRaylib(theme.getBackground()));
        drawRoundedRect(badge, badge.height / 2.0f, toRaylib(theme.getLike()));
        if (badgeScale.get() > 0.7f)
        {
            Fonts::drawTextCentred(text, badge, Theme::FONT_FINE, WHITE, true);
        }
    }
}
