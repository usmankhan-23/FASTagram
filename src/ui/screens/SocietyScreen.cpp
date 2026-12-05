#include "ui/screens/SocietyScreen.h"

#include "core/Theme.h"
#include "ui/screens/PeopleListScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float MEMBER_ROW = 52.0f;

SocietyScreen::SocietyScreen(ScreenManager& screenManager, int societyAccountId)
    : Screen(screenManager),
      societyId(societyAccountId),
      joinButton("Join society", Button::PRIMARY),
      membersButton("Members", Button::SECONDARY),
      nextEventRow("", Button::TEXT),
      nextEventId(-1),
      nextEventGoing(0),
      nextEventTitleY(0.0f),
      headerY(0.0f), membersTitleY(0.0f), postsTitleY(0.0f)
{
    refresh();
}

std::string SocietyScreen::getTitle() const
{
    return "Society";
}

void SocietyScreen::onShow()
{
    refresh();
}

void SocietyScreen::refresh()
{
    AppServices& app = services();

    // Keep the old cards for a moment so the new ones can continue their
    // animations (the heart pop after a like). Only when the list is rebuilt.
    DynamicArray<PostCard> oldPosts = posts;
    posts.clear();
    memberIds.clear();
    Account* society = app.users.findAccount(societyId);
    if (society == nullptr)
    {
        return;
    }
    avatar.setName(society->getDisplayName());
    avatar.setImage(society->getAvatarName());

    // The members that this viewer may see (blocked people are left out).
    const DynamicArray<int>& all = app.groups.getSocietyGroup(societyId)->getMemberIds();
    for (std::size_t i = 0; i < all.size(); i++)
    {
        if (app.visibility.canSeeAccount(app.me(), all[i]))
        {
            memberIds.push_back(all[i]);
        }
    }

    // X3: the next event this society posted (the PostManager finds it).
    nextEventId = -1;
    EventPost* next = app.posts.getNextEventBy(societyId, app.me());
    if (next != nullptr)
    {
        nextEventId = next->getId();
        nextEventTitle = next->getTitle();
        nextEventLine = next->getStartsAt().toDateTimeText() + "  -  " + next->getVenue();
        nextEventGoing = next->countAnswers(EventPost::GOING);
    }

    // The society posts as itself (the visibility rule is applied inside).
    DynamicArray<Post*> list = app.posts.getPostsBy(societyId, app.me());
    for (std::size_t i = 0; i < list.size(); i++)
    {
        PostCard card;
        fillCard(card, *list[i]);
        posts.push_back(card);
    }
    keepCardMotion(posts, oldPosts);
}

void SocietyScreen::layoutAll(Rectangle area)
{
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_L;

    headerY = y;
    avatar.setBounds({ area.x + (area.width - 88.0f) / 2.0f, y, 88.0f, 88.0f });
    y += 88.0f + 12.0f + 28.0f + 22.0f + Theme::SPACE_M;   // avatar, name, member count

    float half = (width - Theme::SPACE_M) / 2.0f;
    joinButton.setBounds({ x, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
    membersButton.setBounds({ x + half + Theme::SPACE_M, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
    y += Theme::BUTTON_HEIGHT + Theme::SPACE_XL;

    // X3: the Next event card.
    nextEventTitleY = y;
    if (nextEventId != -1)
    {
        y += 24.0f;
        nextEventRow.setBounds({ x, y, width, 76.0f });
        y += 76.0f + Theme::SPACE_L;
    }

    membersTitleY = y;
    int shown = static_cast<int>(memberIds.size());
    if (shown > MEMBERS_SHOWN)
    {
        shown = MEMBERS_SHOWN;
    }
    y += 24.0f + shown * MEMBER_ROW + Theme::SPACE_L;
    if (shown == 0)
    {
        y += 24.0f;
    }

    postsTitleY = y;
    y += 26.0f;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        y += posts[i].layoutCard(area.x, y, area.width);   // hairlines separate the posts (as on Home)
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);
}

void SocietyScreen::update(Rectangle area)
{
    AppServices& app = services();
    if (app.users.findAccount(societyId) == nullptr)
    {
        return;
    }

    // Join/Leave shows the current state. A society cannot join itself.
    bool member = app.groups.isSocietyMember(societyId, app.me());
    joinButton.setEnabled(societyId != app.me());
    if (member)
    {
        joinButton.setText("Leave society");
        joinButton.setStyle(Button::SECONDARY);
    }
    else
    {
        joinButton.setText("Join society");
        joinButton.setStyle(Button::PRIMARY);
    }

    scroll.setBounds(area);
    scroll.update();
    layoutAll(area);

    scroll.beginInput();
    joinButton.update();
    membersButton.update();
    if (nextEventId != -1)
    {
        nextEventRow.update();
    }
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        posts[i].update();
    }
    scroll.endInput();

    std::string name = app.users.getDisplayName(societyId);
    bool changed = false;
    if (joinButton.wasClicked())
    {
        // Feature X5: only the member Id list changes.
        if (member)
        {
            app.groups.leaveSociety(societyId, app.me());
            manager.showToast("You left " + name);
        }
        else
        {
            app.groups.joinSociety(societyId, app.me());
            manager.showToast("Welcome to " + name + "!");
        }
        changed = true;
    }
    if (membersButton.wasClicked())
    {
        manager.push(new PeopleListScreen(manager, "Members", memberIds));
    }
    if (nextEventId != -1 && nextEventRow.wasClicked())
    {
        openPost(nextEventId);   // the event screen, with Going / Maybe / Can't go
    }
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (handleCard(posts[i]))
        {
            changed = true;
        }
    }
    if (changed)
    {
        refresh();
        layoutAll(area);
    }
}

void SocietyScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    AppServices& app = services();
    Account* society = app.users.findAccount(societyId);
    if (society == nullptr)
    {
        drawEmptyState(area, Icons::USERS, "Society not found", "This account was deleted.");
        return;
    }

    scroll.beginDraw();

    avatar.draw();
    float y = headerY + 88.0f + 12.0f;
    Fonts::drawTitleCentred(society->getDisplayName(), { area.x, y, area.width, 26.0f },
                            Theme::FONT_TITLE + 2, textMain);   // Inter Bold
    y += 30.0f;
    std::string members = "Society account  -  " + std::to_string(memberIds.size()) + " members";
    Fonts::drawTextCentred(members, { area.x, y, area.width, 18.0f }, Theme::FONT_META, textMuted);

    joinButton.draw();
    membersButton.draw();

    // X3: Next event card
    if (nextEventId != -1)
    {
        drawSectionTitle("NEXT EVENT", x, nextEventTitleY);
        Rectangle card = nextEventRow.getBounds();
        UiDraw::card(card, static_cast<float>(Theme::RADIUS_CARD));
        nextEventRow.draw();
        // The calendar in a soft circle; the "going" count in the brand orange.
        DrawCircleV({ card.x + 28.0f, card.y + card.height / 2.0f }, 20.0f, Widget::toRaylib(theme.getPrimarySoft()));
        Icons::draw(Icons::CALENDAR, { card.x + 28.0f, card.y + card.height / 2.0f }, 20.0f, textMain);
        float textWidth = card.width - 72.0f;
        Fonts::drawText(Fonts::fitText(nextEventTitle, textWidth, Theme::FONT_BODY, true), card.x + 56.0f,
                        card.y + 12.0f, Theme::FONT_BODY, textMain, true);
        Fonts::drawText(Fonts::fitText(nextEventLine, textWidth, Theme::FONT_META), card.x + 56.0f,
                        card.y + 34.0f, Theme::FONT_META, textMuted);
        Fonts::drawText(std::to_string(nextEventGoing) + " going", card.x + 56.0f, card.y + 54.0f,
                        Theme::FONT_CAPTION, Widget::toRaylib(theme.getAccent()), true);
    }

    drawSectionTitle("MEMBERS", x, membersTitleY);
    for (std::size_t i = 0; i < memberIds.size() && static_cast<int>(i) < MEMBERS_SHOWN; i++)
    {
        Account* person = app.users.findAccount(memberIds[i]);
        if (person == nullptr)
        {
            continue;
        }
        float rowY = membersTitleY + 24.0f + i * MEMBER_ROW;
        Avatar personAvatar(person->getDisplayName());
        personAvatar.setImage(person->getAvatarName());
        personAvatar.setBounds({ x, rowY + 6.0f, 40.0f, 40.0f });
        personAvatar.draw();
        Fonts::drawText(person->getDisplayName(), x + 52.0f, rowY + 8.0f, Theme::FONT_BODY, textMain, true);
        Fonts::drawText("@" + person->getUsername() + "  -  " + person->getTypeName(), x + 52.0f, rowY + 29.0f,
                        Theme::FONT_META, textMuted);
    }
    if (memberIds.empty())
    {
        Icons::draw(Icons::USERS, { x + 9.0f, membersTitleY + 34.0f }, 18.0f, Widget::toRaylib(theme.getTextFaint()));
        Fonts::drawText("No members yet - be the first to join!", x + 26.0f, membersTitleY + 26.0f, Theme::FONT_BODY,
                        textMuted);
    }

    drawSectionTitle("POSTS", x, postsTitleY);
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        posts[i].draw();
    }
    if (posts.empty())
    {
        Icons::draw(Icons::PLUS, { x + 9.0f, postsTitleY + 36.0f }, 18.0f, Widget::toRaylib(theme.getTextFaint()));
        Fonts::drawText("No posts yet.", x + 26.0f, postsTitleY + 28.0f, Theme::FONT_BODY, textMuted);
    }

    scroll.endDraw();
    scroll.draw();
}
