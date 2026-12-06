#include "ui/screens/NotificationScreen.h"

#include "core/Theme.h"
#include "ui/screens/ChatListScreen.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/EventDetailScreen.h"
#include "ui/screens/FollowRequestsScreen.h"
#include "ui/screens/LostFoundDetailScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StudyRoomsScreen.h"
#include "ui/screens/YourStoriesScreen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Easing.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 72.0f;

// Row fade-in (drawing only).
static const float ROW_FADE_SECONDS = 0.35f;
static const float ROW_STAGGER = 0.04f;        // delay between one new row and the next
static const float ROW_ALREADY_SHOWN = 100.0f;  // "age" of a row that should not fade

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

    // Remember which notifications were already on the list, so only NEW
    // ones fade in (marking as read or coming back does not replay it).
    DynamicArray<int> shownBefore = notificationIds;
    rowAge.clear();
    int newRows = 0;

    notificationIds.clear();
    actorIds.clear();
    texts.clear();
    iconNames.clear();
    times.clear();
    unread.clear();
    postUnavailable.clear();
    rows.clear();

    DynamicArray<Notification*> list = app.notifications.getNotificationsFor(app.me());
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

        bool wasShown = false;
        for (std::size_t s = 0; s < shownBefore.size(); s++)
        {
            if (shownBefore[s] == notification->getId())
            {
                wasShown = true;
                break;
            }
        }
        if (wasShown)
        {
            rowAge.push_back(ROW_ALREADY_SHOWN);
        }
        else
        {
            rowAge.push_back(-ROW_STAGGER * newRows);   // each new row starts a little later
            newRows++;
        }
    }
}

float NotificationScreen::rowFade(std::size_t row) const
{
    return Easing::easeOutCubic(rowAge[row] / ROW_FADE_SECONDS);
}

// Colour means the kind of notification: pink = like, blue = comment,
// orange (the brand colour) = follow, green = accepted, amber = notice.
Color NotificationScreen::badgeColourFor(const std::string& iconName)
{
    const Theme& theme = Theme::current();
    if (iconName == "heart")
    {
        return Widget::toRaylib(theme.getLike());
    }
    if (iconName == "comment")
    {
        return Widget::toRaylib(theme.getLink());
    }
    if (iconName == "user")
    {
        return Widget::toRaylib(theme.getAccent());
    }
    if (iconName == "check")
    {
        return Widget::toRaylib(theme.getSuccess());
    }
    if (iconName == "send")
    {
        return Widget::toRaylib(theme.getLink());   // messages are blue, like your chat bubbles
    }
    return Widget::toRaylib(theme.getWarning());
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
    // Campus notifications open the campus screen of the item (claims,
    // matches) or event (attendance, check-in); other posts open as usual.
    AppServices& app = services();
    if (app.campusEvents.findEvent(postId) != nullptr)
    {
        manager.push(new EventDetailScreen(manager, postId));
        return;
    }
    if (app.lostFound.findItem(postId) != nullptr)
    {
        manager.push(new LostFoundDetailScreen(manager, postId));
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

// M4 / S4: the existing chat with that person (a normal chat or a request
// waiting for my answer). A chat is never created from a notification.
void NotificationScreen::openChatWith(int accountId)
{
    AppServices& app = services();
    DynamicArray<Chat*> chats = app.chats.getChatsFor(app.me());
    DynamicArray<Chat*> requests = app.chats.getRequestsFor(app.me());
    for (std::size_t i = 0; i < requests.size(); i++)
    {
        chats.push_back(requests[i]);
    }
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        if (chats[i]->getPartnerOf(app.me()) == accountId)
        {
            manager.push(new ChatScreen(manager, chats[i]->getId()));
            return;
        }
    }
    manager.showToast("This chat is no longer available.");
}

void NotificationScreen::openMessageRequests()
{
    manager.push(new ChatListScreen(manager, true));   // M5 inbox
}

void NotificationScreen::openYourStories()
{
    manager.push(new YourStoriesScreen(manager));
}

void NotificationScreen::openStudyRooms()
{
    manager.push(new StudyRoomsScreen(manager));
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
    if (iconName == "send")
    {
        return Icons::SEND;
    }
    return Icons::MEGAPHONE;
}

void NotificationScreen::update(Rectangle area)
{
    float seconds = GetFrameTime();
    for (std::size_t i = 0; i < rowAge.size(); i++)
    {
        if (rowAge[i] < ROW_FADE_SECONDS)
        {
            rowAge[i] += seconds;
        }
    }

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
        DynamicArray<Notification*> list = app.notifications.getNotificationsFor(app.me());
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
            Widget::drawRoundedRect(box, static_cast<float>(Theme::RADIUS_CARD), Widget::toRaylib(theme.getPrimarySoft(), 0.7f));
        }
        row.draw();

        // Avatar with a small round icon showing the kind of notification.
        Account* actor = app.users.findAccount(actorIds[i]);
        // Actor 0 = FASTagram itself (e.g. moderation hid a post automatically).
        std::string name = actorIds[i] == 0 ? "FASTagram" : app.users.getDisplayName(actorIds[i]);
        Avatar avatar(name);
        if (actor != nullptr)
        {
            avatar.setImage(actor->getAvatarName());
        }
        avatar.setBounds({ box.x + 8.0f, box.y + 14.0f, 44.0f, 44.0f });
        avatar.draw();
        Vector2 badge = { box.x + 46.0f, box.y + 52.0f };
        // A ring in the page colour, then the coloured badge with a white icon.
        DrawCircleV(badge, 11.0f, Widget::toRaylib(theme.getBackground()));
        DrawCircleV(badge, 9.0f, badgeColourFor(iconNames[i]));
        Icons::draw(iconFor(iconNames[i]), badge, 11.0f, WHITE, iconNames[i] == "heart");

        // "Name did something." wrapped onto at most two lines, then the time.
        float textX = box.x + 64.0f;
        float textWidth = box.width - 64.0f - 28.0f;
        std::string sentence = name + " " + texts[i];
        DynamicArray<std::string> lines = Fonts::wrapText(sentence, textWidth, Theme::FONT_CAPTION + 1);
        for (std::size_t line = 0; line < lines.size() && line < 2; line++)
        {
            Fonts::drawText(lines[line], textX, box.y + 14.0f + line * 18.0f, Theme::FONT_CAPTION + 1,
                            Widget::toRaylib(theme.getTextMain()), line == 0 && unread[i]);
        }
        // The time, and (in pink) a note when the post can no longer be opened.
        Fonts::drawText(times[i], textX, box.y + 50.0f, Theme::FONT_FINE, Widget::toRaylib(theme.getTextMuted()));
        if (postUnavailable[i])
        {
            // Drawn straight after the time text.
            float timeWidth = Fonts::measureWidth(times[i], Theme::FONT_FINE);
            Fonts::drawText("  -  Post no longer available", textX + timeWidth, box.y + 50.0f, Theme::FONT_FINE,
                            Widget::toRaylib(theme.getDanger()));
        }

        // Unread: a blue dot on the right.
        if (unread[i])
        {
            DrawCircleV({ box.x + box.width - 14.0f, box.y + ROW_HEIGHT / 2.0f }, 5.0f, Widget::toRaylib(theme.getLink()));
        }

        // Fade-in for a new row: a layer in the page colour that clears.
        float shown = rowFade(i);
        if (shown < 1.0f)
        {
            DrawRectangleRec(box, UiDraw::fade(Widget::toRaylib(theme.getBackground()), 1.0f - shown));
        }
    }

    scroll.endDraw();
    scroll.draw();
}
