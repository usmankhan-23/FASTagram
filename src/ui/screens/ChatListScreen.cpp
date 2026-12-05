#include "ui/screens/ChatListScreen.h"

#include "core/Theme.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 72.0f;

ChatListScreen::ChatListScreen(ScreenManager& screenManager, bool showRequests)
    : Screen(screenManager),
      requestsInbox(showRequests),
      requestCount(0),
      requestsRow("", Button::TEXT)
{
    refresh();
}

std::string ChatListScreen::getTitle() const
{
    return requestsInbox ? "Message requests" : "Messages";
}

void ChatListScreen::onShow()
{
    refresh();   // a chat may have new messages or have been opened
}

void ChatListScreen::refresh()
{
    AppServices& app = services();
    DynamicArray<Chat*> chats;
    if (requestsInbox)
    {
        chats = app.chats.getRequestsFor(app.me());   // M5
    }
    else
    {
        chats = app.chats.getChatsFor(app.me());
    }
    requestCount = requestsInbox ? 0 : app.chats.countRequests(app.me());
    chatIds.clear();
    rows.clear();
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        chatIds.push_back(chats[i]->getId());
        rows.push_back(Button("", Button::TEXT));
    }
}

void ChatListScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float y = scroll.getContentTop() + Theme::SPACE_S;
    requestsRow.setVisible(requestCount > 0);
    if (requestCount > 0)
    {
        requestsRow.setBounds({ area.x + 8.0f, y, area.width - 16.0f, 52.0f });
        y += 52.0f;
    }
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].setBounds({ area.x + 8.0f, y, area.width - 16.0f, ROW_HEIGHT });
        y += ROW_HEIGHT;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    if (requestsRow.isVisible())
    {
        requestsRow.update();
    }
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].update();
    }
    scroll.endInput();

    if (requestsRow.isVisible() && requestsRow.wasClicked())
    {
        manager.push(new ChatListScreen(manager, true));
        return;
    }

    for (std::size_t i = 0; i < rows.size(); i++)
    {
        if (rows[i].wasClicked())
        {
            manager.push(new ChatScreen(manager, chatIds[i]));
        }
    }
}

void ChatListScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();

    if (chatIds.empty() && requestsInbox)
    {
        drawEmptyState(area, Icons::SEND, "No message requests",
                       "Messages from people you don't follow wait here until you accept them.");
        return;
    }
    if (chatIds.empty() && requestCount == 0)
    {
        drawEmptyState(area, Icons::SEND, "No messages yet",
                       "Open a profile and press Message to start a chat. The Practice Buddy always answers!");
        return;
    }

    scroll.beginDraw();
    if (requestsRow.isVisible())
    {
        // M5: "Message requests" with the number waiting, like a folder row.
        Rectangle row = requestsRow.getBounds();
        requestsRow.draw();
        Icons::draw(Icons::USERS, { row.x + 32.0f, row.y + row.height / 2.0f }, 22.0f,
                    Widget::toRaylib(theme.getTextMain()));
        Fonts::drawText("Message requests", row.x + 68.0f, row.y + 16.0f, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMain()), true);
        std::string count = std::to_string(requestCount);
        Vector2 centre = { row.x + row.width - 22.0f, row.y + row.height / 2.0f };
        DrawCircleV(centre, 11.0f, Widget::toRaylib(theme.getLike()));
        Fonts::drawTextCentred(count, { centre.x - 11.0f, centre.y - 11.0f, 22.0f, 22.0f }, Theme::FONT_FINE, WHITE,
                               true);
        UiDraw::hairline(row.x, row.y + row.height, row.width);
    }
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        Chat* chat = app.chats.findChat(chatIds[i]);
        if (chat == nullptr)
        {
            continue;
        }
        Account* partner = app.users.findAccount(chat->getPartnerOf(app.me()));
        if (partner == nullptr)
        {
            continue;
        }
        Rectangle row = rows[i].getBounds();
        rows[i].draw();

        Avatar avatar(partner->getDisplayName());
        avatar.setImage(partner->getAvatarName());
        avatar.setBounds({ row.x + 8.0f, row.y + 12.0f, 48.0f, 48.0f });
        avatar.draw();

        // Name, plus the account-kind badge (the practice partner shows "Bot", M6).
        float textX = row.x + 68.0f;
        std::string name = partner->getDisplayName();
        Fonts::drawText(name, textX, row.y + 15.0f, Theme::FONT_BODY, Widget::toRaylib(theme.getTextMain()), true);
        if (partner->repliesAutomatically())
        {
            std::string kind = partner->getTypeName();
            Rectangle badge = { textX + Fonts::measureWidth(name, Theme::FONT_BODY, true) + 8.0f, row.y + 16.0f,
                                Fonts::measureWidth(kind, 11, true) + 12.0f, 16.0f };
            Widget::drawRoundedRect(badge, 8.0f, Widget::toRaylib(theme.getPrimarySoft()));
            Fonts::drawTextCentred(kind, badge, 11, Widget::toRaylib(theme.getTextMuted()), true);
        }

        // M1: the chat computes its own summary line and unread count.
        std::string summary = chat->getSummaryFor(app.me());
        int unread = chat->countUnreadFor(app.me());
        float summaryWidth = row.width - 68.0f - 44.0f;
        Color summaryColour = Widget::toRaylib(theme.getTextMuted());
        if (unread > 0)
        {
            summaryColour = Widget::toRaylib(theme.getTextMain());
        }
        Fonts::drawText(Fonts::fitText(summary, summaryWidth, Theme::FONT_META, unread > 0), textX,
                        row.y + 39.0f, Theme::FONT_META, summaryColour, unread > 0);

        // Unread count in a blue circle on the right (the colour of your bubbles).
        if (unread > 0)
        {
            Vector2 centre = { row.x + row.width - 22.0f, row.y + ROW_HEIGHT / 2.0f };
            DrawCircleV(centre, 11.0f, Widget::toRaylib(theme.getLink()));
            Fonts::drawTextCentred(std::to_string(unread), { centre.x - 11.0f, centre.y - 11.0f, 22.0f, 22.0f },
                                   Theme::FONT_FINE, WHITE, true);
        }
    }

    scroll.endDraw();
    scroll.draw();
}
