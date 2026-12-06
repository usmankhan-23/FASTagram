#include "ui/screens/ForYouScreen.h"

#include "core/Theme.h"
#include "core/Time.h"
#include "models/Account.h"
#include "models/EventPost.h"
#include "models/Group.h"
#include "models/Listing.h"
#include "models/Post.h"
#include "models/StudyRoomInfo.h"
#include "ui/screens/EventDetailScreen.h"
#include "ui/screens/ListingDetailScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StudyRoomScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 64.0f;
static const float HEADER_HEIGHT = 34.0f;
static const float FOLLOW_WIDTH = 84.0f;

// How many of each kind are shown.
static const int POST_COUNT = 5;
static const int PEOPLE_COUNT = 5;
static const int EVENT_COUNT = 3;
static const int LISTING_COUNT = 3;
static const int ROOM_COUNT = 3;

ForYouScreen::ForYouScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      introY(0.0f)
{
    for (int i = 0; i < MAX_ROWS; i++)
    {
        rows[i] = Button("", Button::TEXT);
        followButtons[i] = Button("Follow", Button::PRIMARY);
    }
    refresh();
}

std::string ForYouScreen::getTitle() const
{
    return "For you";
}

void ForYouScreen::onShow()
{
    refresh();   // e.g. after joining an event, it is no longer suggested
}

// Asks the engine again and puts the sections one after another.
void ForYouScreen::refresh()
{
    AppServices& app = services();
    Time now = Time::now();
    items.clear();
    DynamicArray<Recommendation> parts[Recommendation::KIND_COUNT] = {
        app.recommendations.recommendPosts(app.me(), POST_COUNT, now),
        app.recommendations.recommendPeople(app.me(), PEOPLE_COUNT),
        app.recommendations.recommendEvents(app.me(), EVENT_COUNT, now),
        app.recommendations.recommendListings(app.me(), LISTING_COUNT, now),
        app.recommendations.recommendRooms(app.me(), ROOM_COUNT, now)
    };
    for (int k = 0; k < Recommendation::KIND_COUNT; k++)
    {
        for (std::size_t i = 0; i < parts[k].size() && static_cast<int>(items.size()) < MAX_ROWS; i++)
        {
            items.push_back(parts[k][i]);
        }
    }
}

std::string ForYouScreen::describe(const Recommendation& item, std::string& secondLine) const
{
    AppServices& app = services();
    secondLine = "";
    switch (item.getKind())
    {
    case Recommendation::POST:
    {
        Post* post = app.posts.findPost(item.getItemId());
        if (post == nullptr || !app.visibility.canSeePost(app.me(), *post))
        {
            return "";
        }
        Account* author = app.users.findAccount(post->getAuthorId());
        secondLine = post->getShortText();
        return author == nullptr ? "Post" : author->getDisplayName();
    }
    case Recommendation::PERSON:
    {
        Account* person = app.users.findAccount(item.getItemId());
        if (person == nullptr || !app.visibility.canSeeAccount(app.me(), person->getId()))
        {
            return "";
        }
        secondLine = "@" + person->getUsername() + " - " + person->getTypeName();
        return person->getDisplayName();
    }
    case Recommendation::EVENT:
    {
        EventPost* event = app.campusEvents.findEvent(item.getItemId());
        if (event == nullptr || !app.visibility.canSeePost(app.me(), *event))
        {
            return "";
        }
        secondLine = event->getStartsAt().toDateTimeText() + " - " + event->getVenue();
        return event->getTitle();
    }
    case Recommendation::LISTING:
    {
        Listing* listing = app.market.findVisibleListing(item.getItemId(), app.me());
        if (listing == nullptr)
        {
            return "";
        }
        secondLine = "Rs " + std::to_string(listing->getPrice()) + " - " +
                     Listing::getCategoryName(listing->getCategory());
        return listing->getTitle();
    }
    case Recommendation::ROOM:
    {
        StudyRoomInfo* info = app.rooms.findRoomInfo(item.getItemId());
        DynamicArray<Group*> mine = app.rooms.getRoomsOf(app.me());
        for (std::size_t i = 0; i < mine.size(); i++)
        {
            if (mine[i]->getId() == item.getItemId())
            {
                return "";   // joined meanwhile
            }
        }
        DynamicArray<Group*> open = app.rooms.discoverRooms(app.me(), "");
        for (std::size_t i = 0; i < open.size(); i++)
        {
            if (open[i]->getId() == item.getItemId())
            {
                secondLine = info == nullptr ? "Study room" : info->getSubject() + " " + info->getCourseCode();
                return open[i]->getName();
            }
        }
        return "";
    }
    default:
        return "";
    }
}

void ForYouScreen::openItem(const Recommendation& item)
{
    switch (item.getKind())
    {
    case Recommendation::POST:    openPost(item.getItemId()); break;
    case Recommendation::PERSON:  openProfile(item.getItemId()); break;
    case Recommendation::EVENT:   manager.push(new EventDetailScreen(manager, item.getItemId())); break;
    case Recommendation::LISTING: manager.push(new ListingDetailScreen(manager, item.getItemId())); break;
    case Recommendation::ROOM:    manager.push(new StudyRoomScreen(manager, item.getItemId())); break;
    }
}

void ForYouScreen::update(Rectangle area)
{
    AppServices& app = services();
    scroll.setBounds(area);
    scroll.update();

    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    introY = y;
    y += 44.0f;
    headerYs.clear();
    headerKinds.clear();
    int lastKind = -1;
    for (int i = 0; i < MAX_ROWS; i++)
    {
        bool used = static_cast<std::size_t>(i) < items.size();
        std::string second;
        if (used && describe(items[static_cast<std::size_t>(i)], second).empty())
        {
            used = false;   // gone or hidden since the list was made
        }
        rows[i].setVisible(used);
        followButtons[i].setVisible(used && items[static_cast<std::size_t>(i)].getKind() == Recommendation::PERSON);
        if (!used)
        {
            continue;
        }
        int kind = items[static_cast<std::size_t>(i)].getKind();
        if (kind != lastKind)
        {
            headerYs.push_back(y);
            headerKinds.push_back(kind);
            y += HEADER_HEIGHT;
            lastKind = kind;
        }
        rows[i].setBounds({ x, y, width, ROW_HEIGHT - 6.0f });
        avatars[i].setBounds({ x + 8.0f, y + 12.0f, 34.0f, 34.0f });
        if (kind == Recommendation::PERSON)
        {
            Account* person = app.users.findAccount(items[static_cast<std::size_t>(i)].getItemId());
            avatars[i].setName(person == nullptr ? "" : person->getDisplayName());
            avatars[i].setImage(person == nullptr ? "" : person->getAvatarName());
            followButtons[i].setText(person != nullptr && person->isPrivate() ? "Request" : "Follow");
        }
        followButtons[i].setBounds({ x + width - FOLLOW_WIDTH - 6.0f, y + 13.0f, FOLLOW_WIDTH,
                                     static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        y += ROW_HEIGHT;
    }
    y += Theme::SPACE_XL;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    // The Follow buttons first: a click on one must not also open the row.
    for (int i = 0; i < MAX_ROWS; i++)
    {
        followButtons[i].update();
    }
    for (int i = 0; i < MAX_ROWS; i++)
    {
        if (!followButtons[i].isHovered())
        {
            rows[i].update();
        }
    }
    scroll.endInput();

    for (int i = 0; i < MAX_ROWS && static_cast<std::size_t>(i) < items.size(); i++)
    {
        const Recommendation& item = items[static_cast<std::size_t>(i)];
        if (followButtons[i].wasClicked())
        {
            int personId = item.getItemId();
            app.users.follow(app.me(), personId);
            Account* person = app.users.findAccount(personId);
            std::string name = person == nullptr ? "them" : person->getDisplayName();
            manager.showToast(app.users.isFollowing(app.me(), personId) ? "Following " + name
                                                                          : "Request sent to " + name);
            refresh();
            return;
        }
        if (rows[i].wasClicked())
        {
            openItem(item);
            return;
        }
    }
}

void ForYouScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    Color link = Widget::toRaylib(theme.getLink());
    float x = area.x + Theme::SPACE_L;

    bool anyRow = false;
    for (int i = 0; i < MAX_ROWS; i++)
    {
        if (rows[i].isVisible())
        {
            anyRow = true;
        }
    }
    if (!anyRow)
    {
        drawEmptyState(area, Icons::HEART, "Nothing to suggest yet",
                       "Like, save, follow and join a few things - suggestions come from what you do.");
        return;
    }

    scroll.beginDraw();
    Fonts::drawText("Picked from what you like, save, follow and join.", x, introY, Theme::FONT_META, textMuted);
    Fonts::drawText("Each suggestion says why it is here.", x, introY + 18.0f, Theme::FONT_META, textMuted);
    for (std::size_t h = 0; h < headerYs.size(); h++)
    {
        drawSectionTitle(Recommendation::getKindName(headerKinds[h]), x, headerYs[h] + 8.0f);
    }

    static const Icons::Type kindIcons[Recommendation::KIND_COUNT] = { Icons::HEART, Icons::USER, Icons::CALENDAR,
                                                                       Icons::BOOKMARK, Icons::USERS };
    for (int i = 0; i < MAX_ROWS && static_cast<std::size_t>(i) < items.size(); i++)
    {
        if (!rows[i].isVisible())
        {
            continue;
        }
        const Recommendation& item = items[static_cast<std::size_t>(i)];
        Rectangle box = rows[i].getBounds();
        if (rows[i].isHovered())
        {
            UiDraw::raisedCard(box, 12.0f);
        }
        else
        {
            UiDraw::card(box, 12.0f);
        }
        bool person = item.getKind() == Recommendation::PERSON;
        if (person)
        {
            avatars[i].draw();
        }
        else
        {
            Vector2 centre = { box.x + 25.0f, box.y + box.height / 2.0f };
            DrawCircleV(centre, 17.0f, Widget::toRaylib(theme.getPrimarySoft()));
            Icons::draw(kindIcons[item.getKind()], centre, 16.0f, textMain);
        }
        std::string second;
        std::string first = describe(item, second);
        float textX = box.x + 52.0f;
        float textWidth = box.width - 60.0f - (person ? FOLLOW_WIDTH + 8.0f : 0.0f);
        Fonts::drawText(Fonts::fitText(first, textWidth, Theme::FONT_BODY, true), textX, box.y + 5.0f,
                        Theme::FONT_BODY, textMain, true);
        Fonts::drawText(Fonts::fitText(second, textWidth, Theme::FONT_META), textX, box.y + 23.0f,
                        Theme::FONT_META, textMuted);
        // The reason, in the link colour so it reads as "why", with words.
        Fonts::drawText(Fonts::fitText(item.getReason(), textWidth, Theme::FONT_FINE), textX, box.y + 40.0f,
                        Theme::FONT_FINE, link);
        if (person)
        {
            followButtons[i].draw();
        }
    }
    scroll.endDraw();
    scroll.draw();
}
