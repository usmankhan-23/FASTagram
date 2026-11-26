#include "ui/widgets/BottomBar.h"

#include <string>

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"

BottomBar::BottomBar()
    : Widget(),
      activeTab(0),
      clickedTab(-1),
      unreadCount(0)
{
    // The order here is the order of the tabs on screen.
    Icons::Type icons[TAB_COUNT] = { Icons::HOME, Icons::SEARCH, Icons::PLUS, Icons::BELL, Icons::USER };
    const char* names[TAB_COUNT] = { "Home", "Explore", "New post (Ctrl+N)", "Notifications", "Profile" };

    for (int i = 0; i < TAB_COUNT; i++)
    {
        tabButtons[i] = Button("", Button::ICON);
        tabButtons[i].setIcon(icons[i]);
        tabButtons[i].setTooltip(names[i]);
    }
}

void BottomBar::setActiveTab(int tabIndex)
{
    activeTab = tabIndex;
}

void BottomBar::setUnreadCount(int count)
{
    unreadCount = count;
}

int BottomBar::getClickedTab() const
{
    return clickedTab;
}

void BottomBar::update()
{
    clickedTab = -1;

    // Five equal slots across the bar, each with a 44 x 44 button in the middle.
    float slotWidth = bounds.width / TAB_COUNT;
    float buttonSize = 44.0f;
    for (int i = 0; i < TAB_COUNT; i++)
    {
        float x = bounds.x + slotWidth * i + (slotWidth - buttonSize) / 2.0f;
        float y = bounds.y + (bounds.height - buttonSize) / 2.0f;
        tabButtons[i].setBounds({ x, y, buttonSize, buttonSize });
        tabButtons[i].setSelected(i == activeTab);
        tabButtons[i].update();

        if (tabButtons[i].wasClicked())
        {
            clickedTab = i;
        }
    }
}

void BottomBar::draw() const
{
    const Theme& theme = Theme::current();

    DrawRectangleRec(bounds, toRaylib(theme.getSurface()));
    DrawLineEx({ bounds.x, bounds.y + 0.5f }, { bounds.x + bounds.width, bounds.y + 0.5f },
               1.0f, toRaylib(theme.getBorder()));

    for (int i = 0; i < TAB_COUNT; i++)
    {
        tabButtons[i].draw();

        // A short green line under the active tab.
        if (i == activeTab)
        {
            Rectangle tabArea = tabButtons[i].getBounds();
            Rectangle marker = { tabArea.x + tabArea.width / 2.0f - 10.0f,
                                 tabArea.y + tabArea.height + 2.0f, 20.0f, 3.0f };
            drawRoundedRect(marker, 1.5f, toRaylib(theme.getPrimary()));
        }
    }

    // F6: a small red badge with the unread count at the top right of the bell.
    if (unreadCount > 0)
    {
        std::string text = std::to_string(unreadCount);
        if (unreadCount > 9)
        {
            text = "9+";
        }
        Rectangle bell = tabButtons[BELL_TAB].getBounds();
        float badgeWidth = Fonts::measureWidth(text, Theme::FONT_CAPTION, true) + 10.0f;
        if (badgeWidth < 18.0f)
        {
            badgeWidth = 18.0f;
        }
        Rectangle badge = { bell.x + bell.width - badgeWidth + 2.0f, bell.y + 2.0f, badgeWidth, 18.0f };
        drawRoundedRect(badge, 9.0f, toRaylib(theme.getDanger()));
        Fonts::drawTextCentred(text, badge, Theme::FONT_CAPTION, WHITE, true);
    }
}
