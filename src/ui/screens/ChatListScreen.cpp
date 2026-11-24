#include "ui/screens/ChatListScreen.h"

#include "core/Theme.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 72.0f;

ChatListScreen::ChatListScreen(ScreenManager& screenManager)
    : Screen(screenManager)
{
}

std::string ChatListScreen::getTitle() const
{
    return "Messages";
}

void ChatListScreen::update(Rectangle area)
{
    // A chat may have been started from a profile, so the list can grow.
    while (static_cast<int>(rows.size()) < SampleContent::getChatCount())
    {
        rows.push_back(Button("", Button::TEXT));
    }

    scroll.setBounds(area);
    scroll.update();
    float y = scroll.getContentTop() + Theme::SPACE_S;
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].setBounds({ area.x + 8.0f, y, area.width - 16.0f, ROW_HEIGHT });
        y += ROW_HEIGHT;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].update();
    }
    scroll.endInput();

    for (std::size_t i = 0; i < rows.size(); i++)
    {
        if (rows[i].wasClicked())
        {
            manager.push(new ChatScreen(manager, static_cast<int>(i)));
        }
    }
}

void ChatListScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    (void)area;
    scroll.beginDraw();

    for (std::size_t i = 0; i < rows.size(); i++)
    {
        int chat = static_cast<int>(i);
        int partner = SampleContent::getChatPartner(chat);
        Rectangle row = rows[i].getBounds();
        rows[i].draw();

        Avatar avatar(SampleContent::getPersonName(partner));
        avatar.setBounds({ row.x + 8.0f, row.y + 12.0f, 48.0f, 48.0f });
        avatar.draw();

        // Name, plus a "Bot" badge for the practice partner (feature M6).
        float textX = row.x + 68.0f;
        std::string name = SampleContent::getPersonName(partner);
        Fonts::drawText(name, textX, row.y + 15.0f, Theme::FONT_BODY, Widget::toRaylib(theme.getTextMain()), true);
        if (SampleContent::getPersonType(partner) == "Bot")
        {
            Rectangle badge = { textX + Fonts::measureWidth(name, Theme::FONT_BODY, true) + 8.0f, row.y + 16.0f,
                                Fonts::measureWidth("Bot", 11, true) + 12.0f, 16.0f };
            Widget::drawRoundedRect(badge, 8.0f, Widget::toRaylib(theme.getPrimarySoft()));
            Fonts::drawTextCentred("Bot", badge, 11, Widget::toRaylib(theme.getPrimary()), true);
        }

        // The last message is the summary line ("You: ..." for your own).
        std::vector<int> messages = SampleContent::getMessagesOfChat(chat);
        std::string summary = "No messages yet";
        if (!messages.empty())
        {
            int last = messages.back();
            summary = SampleContent::getMessageText(last);
            if (SampleContent::isMessagePhoto(last))
            {
                summary = "Photo";
            }
            if (SampleContent::isMessageMine(last))
            {
                summary = "You: " + summary;
            }
        }
        int unread = SampleContent::getUnreadCount(chat);
        float summaryWidth = row.width - 68.0f - 44.0f;
        Color summaryColour = Widget::toRaylib(theme.getTextMuted());
        if (unread > 0)
        {
            summaryColour = Widget::toRaylib(theme.getTextMain());
        }
        Fonts::drawText(Fonts::fitText(summary, summaryWidth, Theme::FONT_CAPTION + 1, unread > 0), textX,
                        row.y + 39.0f, Theme::FONT_CAPTION + 1, summaryColour, unread > 0);

        // Unread count in a green circle on the right.
        if (unread > 0)
        {
            Vector2 centre = { row.x + row.width - 22.0f, row.y + ROW_HEIGHT / 2.0f };
            DrawCircleV(centre, 11.0f, Widget::toRaylib(theme.getPrimary()));
            Fonts::drawTextCentred(std::to_string(unread), { centre.x - 11.0f, centre.y - 11.0f, 22.0f, 22.0f },
                                   Theme::FONT_CAPTION, Widget::toRaylib(theme.getOnPrimary()), true);
        }
    }

    scroll.endDraw();
    scroll.draw();
}
