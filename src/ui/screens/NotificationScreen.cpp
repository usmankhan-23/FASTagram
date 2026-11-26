#include "ui/screens/NotificationScreen.h"

#include "core/Theme.h"
#include "ui/screens/FollowRequestsScreen.h"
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
    refresh();
}

std::string NotificationScreen::getTitle() const
{
    return "Notifications";
}

void NotificationScreen::refresh()
{
    AppServices& app = services();
    notificationIds.clear();
    actorIds.clear();
    texts.clear();
    iconNames.clear();
    times.clear();
    unread.clear();
    postUnavailable.clear();
    rows.clear();

    std::vector<Notification*> list = app.notifications.getNotificationsFor(app.me());
    for (std::size_t i = 0; i < list.size(); i++)
    {
        Notification* notification = list[i];
        notificationIds.push_back(notification->getId());
        actorIds.push_back(notification->getActorId());
        texts.push_back(notification->getText());          // virtual: each kind its own text
        iconNames.push_back(notification->getIconName());  // ... and its own icon
        times.push_back(notification->getCreatedAt().labelSince(Time::now()));
        unread.push_back(!notification->isRead());
        // -1 = not about a post (e.g. a follow).
        postUnavailable.push_back(notification->getPostId() != -1 && !canOpenPost(notification->getPostId()));
        rows.push_back(Button("", Button::TEXT));
    }
}

void NotificationScreen::onShow()
{
    refresh();
}

void NotificationScreen::addTopBarActions(TopBar& bar) const
{
    if (!notificationIds.empty())
    {
        bar.setTextAction(0, "Clear");
        bar.setTextAction(1, "Mark all");
    }
}

void NotificationScreen::onTopBarAction(int slot)
{
    if (slot == 1)
    {
        // Feature N2: the manager changes the read state of all of them.
        services().notifications.markAllRead(services().me());
        refresh();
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
        services().notifications.clearAll(services().me());
        refresh();
    }
}

// --- NotificationNavigator (called by a notification's own onClick) ---

// The post screen opens only a post that exists and that the visibility rule
// lets this viewer see (an archived post: its author only, P9).
bool NotificationScreen::canOpenPost(int postId) const
{
    AppServices& app = services();
    Post* post = app.posts.findPost(postId);
    return post != nullptr && app.visibility.canSeePost(app.me(), *post);
}

void NotificationScreen::openPost(int postId)
{
    if (!canOpenPost(postId))
    {
        manager.showToast("This post is no longer available.");
        return;
    }
    Screen::openPost(postId);
}

void NotificationScreen::openProfile(int accountId)
{
    Screen::openProfile(accountId);
}

void NotificationScreen::openFollowRequests()
{
    manager.push(new FollowRequestsScreen(manager));
}

Icons::Type NotificationScreen::iconFor(const std::string& iconName)
{
    if (iconName == "heart")
    {
        return Icons::HEART;
    }
    if (iconName == "comment")
    {
        return Icons::COMMENT;
    }
    if (iconName == "user")
    {
        return Icons::USER;
    }
    if (iconName == "check")
    {
        return Icons::CHECK;
    }
    return Icons::MEGAPHONE;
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

    AppServices& app = services();
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        if (!rows[i].wasClicked())
        {
            continue;
        }
        int id = notificationIds[i];
        app.notifications.markRead(id);   // N2

        // N1: the notification itself decides what its click does.
        std::vector<Notification*> list = app.notifications.getNotificationsFor(app.me());
        for (std::size_t n = 0; n < list.size(); n++)
        {
            if (list[n]->getId() == id)
            {
                list[n]->onClick(*this);
                break;
            }
        }
        refresh();
        break;
    }
}

void NotificationScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();

    if (notificationIds.empty())
    {
        drawEmptyState(area, Icons::BELL, "You're all caught up",
                       "New likes, comments and followers will appear here.");
        return;
    }

    scroll.beginDraw();

    int newCount = app.notifications.countUnread(app.me());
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
        if (box.y + box.height < area.y || box.y > area.y + area.height)
        {
            continue;   // not visible
        }

        // Unread rows get a soft background.
        if (unread[i])
        {
            Widget::drawRoundedRect(box, static_cast<float>(Theme::RADIUS_CARD), Widget::toRaylib(theme.getPrimarySoft(), 0.6f));
        }
        row.draw();

        // Avatar with a small round icon showing the kind of notification.
        Account* actor = app.users.findAccount(actorIds[i]);
        std::string name = app.users.getDisplayName(actorIds[i]);
        Avatar avatar(name);
        if (actor != nullptr)
        {
            avatar.setImage(actor->getAvatarName());
        }
        avatar.setBounds({ box.x + 8.0f, box.y + 14.0f, 44.0f, 44.0f });
        avatar.draw();
        Vector2 badge = { box.x + 46.0f, box.y + 52.0f };
        DrawCircleV(badge, 11.0f, Widget::toRaylib(theme.getSurface()));
        DrawCircleV(badge, 9.0f, Widget::toRaylib(theme.getPrimary()));
        Icons::draw(iconFor(iconNames[i]), badge, 11.0f, Widget::toRaylib(theme.getOnPrimary()),
                    iconNames[i] == "heart");

        // "Name did something." wrapped onto at most two lines, then the time.
        float textX = box.x + 64.0f;
        float textWidth = box.width - 64.0f - 28.0f;
        std::string sentence = name + " " + texts[i];
        std::vector<std::string> lines = Fonts::wrapText(sentence, textWidth, Theme::FONT_CAPTION + 1);
        for (std::size_t line = 0; line < lines.size() && line < 2; line++)
        {
            Fonts::drawText(lines[line], textX, box.y + 14.0f + line * 18.0f, Theme::FONT_CAPTION + 1,
                            Widget::toRaylib(theme.getTextMain()), line == 0 && unread[i]);
        }
        std::string timeLine = times[i];
        if (postUnavailable[i])
        {
            timeLine += "  -  Post no longer available";
        }
        Fonts::drawText(timeLine, textX, box.y + 50.0f, Theme::FONT_CAPTION, Widget::toRaylib(theme.getTextMuted()));

        if (unread[i])
        {
            DrawCircleV({ box.x + box.width - 14.0f, box.y + ROW_HEIGHT / 2.0f }, 5.0f, Widget::toRaylib(theme.getPrimary()));
        }
    }

    scroll.endDraw();
    scroll.draw();
}
