#include "ui/screens/NotificationScreen.h"

#include "core/Theme.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/ProfileScreen.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 72.0f;

NotificationScreen::NotificationScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      headerY(0.0f)
{
    // Sample notifications (people are SampleContent indexes).
    add(MESSAGE, 1, "sent you a message: \"Great, see you there!\"", "2 min ago", -1, true);
    add(LIKE, 1, "liked your photo.", "5 min ago", 0, true);
    add(COMMENT, 2, "commented: \"Agreed, great work.\"", "12 min ago", 0, true);
    add(FOLLOW, 7, "started following you.", "1 h ago", -1, true);
    add(NOTICE, 6, "posted a notice: Mid-term exams start on Monday", "2 h ago", 5, false);
    add(REQUEST_ACCEPTED, 3, "accepted your follow request.", "Yesterday", -1, false);
    add(LIKE, 4, "liked your comment.", "2 days ago", 3, false);
}

void NotificationScreen::add(Kind kind, int person, const std::string& text, const std::string& time,
                             int post, bool isUnread)
{
    kinds.push_back(kind);
    people.push_back(person);
    texts.push_back(text);
    times.push_back(time);
    posts.push_back(post);
    unread.push_back(isUnread);
    rows.push_back(Button("", Button::TEXT));
}

std::string NotificationScreen::getTitle() const
{
    return "Notifications";
}

void NotificationScreen::addTopBarActions(TopBar& bar) const
{
    if (!kinds.empty())
    {
        bar.setTextAction(0, "Clear");
        bar.setTextAction(1, "Mark all");
    }
}

void NotificationScreen::onTopBarAction(int slot)
{
    if (slot == 1)
    {
        // Feature N2: the read state of every notification changes in one place.
        for (std::size_t i = 0; i < unread.size(); i++)
        {
            unread[i] = false;
        }
        manager.showToast("All notifications marked as read");
    }
    else if (slot == 0)
    {
        manager.askToConfirm(this, CLEAR_REQUEST, "Clear notifications?",
                             "All notifications will be removed from the list.", "Clear", true);
    }
}

void NotificationScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId == CLEAR_REQUEST && confirmed)
    {
        kinds.clear();
        people.clear();
        texts.clear();
        times.clear();
        posts.clear();
        unread.clear();
        rows.clear();
    }
}

int NotificationScreen::countUnread() const
{
    int count = 0;
    for (std::size_t i = 0; i < unread.size(); i++)
    {
        if (unread[i])
        {
            count++;
        }
    }
    return count;
}

Icons::Type NotificationScreen::iconFor(Kind kind)
{
    if (kind == LIKE)
    {
        return Icons::HEART;
    }
    if (kind == COMMENT)
    {
        return Icons::COMMENT;
    }
    if (kind == FOLLOW)
    {
        return Icons::USER;
    }
    if (kind == REQUEST_ACCEPTED)
    {
        return Icons::CHECK;
    }
    if (kind == MESSAGE)
    {
        return Icons::SEND;
    }
    return Icons::MEGAPHONE;
}

// Each kind of notification has its own click action (feature N1).
void NotificationScreen::openNotification(int index)
{
    unread[index] = false;
    Kind kind = kinds[index];
    if (kind == LIKE || kind == COMMENT || kind == NOTICE)
    {
        manager.push(new PostDetailScreen(manager, posts[index]));
    }
    else if (kind == MESSAGE)
    {
        manager.push(new ChatScreen(manager, SampleContent::findOrCreateChat(people[index])));
    }
    else
    {
        ProfileScreen::openProfile(manager, people[index]);
    }
}

void NotificationScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();

    float y = scroll.getContentTop() + Theme::SPACE_M;
    headerY = y;
    y += 26.0f;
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
            openNotification(static_cast<int>(i));
            break;
        }
    }
}

void NotificationScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();

    if (kinds.empty())
    {
        drawEmptyState(area, Icons::BELL, "You're all caught up",
                       "New likes, comments and followers will appear here.");
        return;
    }

    scroll.beginDraw();

    int newCount = countUnread();
    std::string header = "No new notifications";
    if (newCount == 1)
    {
        header = "1 new notification";
    }
    else if (newCount > 1)
    {
        header = std::to_string(newCount) + " new notifications";
    }
    drawSectionTitle(header, area.x + Theme::SPACE_L, headerY);

    for (std::size_t i = 0; i < rows.size(); i++)
    {
        const Button& row = rows[i];
        Rectangle box = row.getBounds();

        // Unread rows get a soft background.
        if (unread[i])
        {
            Widget::drawRoundedRect(box, static_cast<float>(Theme::RADIUS_CARD), Widget::toRaylib(theme.getPrimarySoft(), 0.6f));
        }
        row.draw();

        // Avatar with a small round icon showing the kind of notification.
        Avatar avatar(SampleContent::getPersonName(people[i]));
        avatar.setBounds({ box.x + 8.0f, box.y + 14.0f, 44.0f, 44.0f });
        avatar.draw();
        Vector2 badge = { box.x + 46.0f, box.y + 52.0f };
        DrawCircleV(badge, 11.0f, Widget::toRaylib(theme.getSurface()));
        DrawCircleV(badge, 9.0f, Widget::toRaylib(theme.getPrimary()));
        Icons::draw(iconFor(kinds[i]), badge, 11.0f, Widget::toRaylib(theme.getOnPrimary()), kinds[i] == LIKE);

        // "Name did something." wrapped onto at most two lines, then the time.
        float textX = box.x + 64.0f;
        float textWidth = box.width - 64.0f - 28.0f;
        std::string sentence = SampleContent::getPersonName(people[i]) + " " + texts[i];
        std::vector<std::string> lines = Fonts::wrapText(sentence, textWidth, Theme::FONT_CAPTION + 1);
        for (std::size_t line = 0; line < lines.size() && line < 2; line++)
        {
            Fonts::drawText(lines[line], textX, box.y + 14.0f + line * 18.0f, Theme::FONT_CAPTION + 1,
                            Widget::toRaylib(theme.getTextMain()), line == 0 && unread[i]);
        }
        Fonts::drawText(times[i], textX, box.y + 50.0f, Theme::FONT_CAPTION, Widget::toRaylib(theme.getTextMuted()));

        if (unread[i])
        {
            DrawCircleV({ box.x + box.width - 14.0f, box.y + ROW_HEIGHT / 2.0f }, 5.0f, Widget::toRaylib(theme.getPrimary()));
        }
    }

    scroll.endDraw();
    scroll.draw();
}
