#include "ui/screens/CampusHubScreen.h"

#include "core/Theme.h"
#include "core/Time.h"
#include "ui/screens/AnonymousBoardScreen.h"
#include "ui/screens/CampusScreen.h"
#include "ui/screens/EventsScreen.h"
#include "ui/screens/ForYouScreen.h"
#include "ui/screens/LostFoundScreen.h"
#include "ui/screens/MarketplaceScreen.h"
#include "ui/screens/ReelsScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StudyRoomsScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float TILE_HEIGHT = 92.0f;
static const float TILE_GAP = 10.0f;

CampusHubScreen::CampusHubScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      introY(0.0f)
{
    for (int i = 0; i < TILE_COUNT; i++)
    {
        tiles[i] = Button("", Button::TEXT);
    }
}

std::string CampusHubScreen::getTitle() const
{
    return "Campus";
}

// A live line under each tile's name, asked from the managers each frame.
std::string CampusHubScreen::getSubtitle(int tile) const
{
    AppServices& app = services();
    Time now = Time::now();
    switch (tile)
    {
    case FOR_YOU:
        return "Picked for you from what you follow and like";
    case EVENTS:
    {
        int count = static_cast<int>(app.campusEvents.discover(app.me(), EventManager::ANY_CATEGORY,
                                                               EventManager::UPCOMING, "", now).size());
        return std::to_string(count) + (count == 1 ? " upcoming event" : " upcoming events");
    }
    case MARKET:
    {
        int count = static_cast<int>(app.market.browse(app.me(), MarketplaceManager::ANY_CATEGORY, "", -1,
                                                       MarketplaceManager::NEWEST).size());
        return std::to_string(count) + (count == 1 ? " item for sale" : " items for sale");
    }
    case ROOMS:
    {
        int mine = static_cast<int>(app.rooms.getRoomsOf(app.me()).size());
        int sessions = static_cast<int>(app.rooms.getUpcomingSessionsFor(app.me(), now).size());
        return std::to_string(mine) + " rooms - " + std::to_string(sessions) + " sessions ahead";
    }
    case LOST_FOUND:
    {
        int open = static_cast<int>(app.lostFound.browse(app.me(), LostFoundManager::ANY_KIND,
                                                         LostFoundManager::ANY_CATEGORY, true, "").size());
        return std::to_string(open) + " open reports";
    }
    case ANONYMOUS:
        return "Speak freely - your name is never shown";
    case REELS:
        return "Short campus videos";
    default:
        return "Notices from faculty and societies";
    }
}

void CampusHubScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    introY = y;
    y += 34.0f;
    float half = (width - TILE_GAP) / 2.0f;
    for (int i = 0; i < TILE_COUNT; i++)
    {
        int column = i % 2;
        int row = i / 2;
        tiles[i].setBounds({ x + column * (half + TILE_GAP), y + row * (TILE_HEIGHT + TILE_GAP), half, TILE_HEIGHT });
    }
    y += ((TILE_COUNT + 1) / 2) * (TILE_HEIGHT + TILE_GAP) + Theme::SPACE_L;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    for (int i = 0; i < TILE_COUNT; i++)
    {
        tiles[i].update();
    }
    scroll.endInput();

    for (int i = 0; i < TILE_COUNT; i++)
    {
        if (!tiles[i].wasClicked())
        {
            continue;
        }
        switch (i)
        {
        case EVENTS:     manager.push(new EventsScreen(manager)); break;
        case MARKET:     manager.push(new MarketplaceScreen(manager)); break;
        case ROOMS:      manager.push(new StudyRoomsScreen(manager)); break;
        case LOST_FOUND: manager.push(new LostFoundScreen(manager)); break;
        case ANONYMOUS:  manager.push(new AnonymousBoardScreen(manager)); break;
        case BOARD:      manager.push(new CampusScreen(manager)); break;
        case FOR_YOU:    manager.push(new ForYouScreen(manager)); break;
        case REELS:      manager.push(new ReelsScreen(manager, -1)); break;
        default:         break;
        }
        return;
    }
}

void CampusHubScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    scroll.beginDraw();
    Fonts::drawText("Everything happening at FAST, in one place.", area.x + Theme::SPACE_L, introY,
                    Theme::FONT_BODY, textMuted);

    static const char* names[TILE_COUNT] = { "For you", "Events", "Marketplace", "Study rooms", "Lost & Found",
                                             "Anonymous", "Reels", "Notice board" };
    static const Icons::Type icons[TILE_COUNT] = { Icons::HEART, Icons::CALENDAR, Icons::BOOKMARK, Icons::USERS,
                                                   Icons::PIN, Icons::COMMENT, Icons::PLUS, Icons::MEGAPHONE };
    for (int i = 0; i < TILE_COUNT; i++)
    {
        Rectangle tile = tiles[i].getBounds();
        if (tiles[i].isHovered())
        {
            UiDraw::raisedCard(tile, static_cast<float>(Theme::RADIUS_CARD));
        }
        else
        {
            UiDraw::card(tile, static_cast<float>(Theme::RADIUS_CARD));
        }
        DrawCircleV({ tile.x + 28.0f, tile.y + 28.0f }, 17.0f, Widget::toRaylib(theme.getPrimarySoft()));
        Icons::draw(icons[i], { tile.x + 28.0f, tile.y + 28.0f }, 18.0f, textMain);
        Fonts::drawText(names[i], tile.x + 14.0f, tile.y + 52.0f, Theme::FONT_BODY, textMain, true);
        std::string subtitle = Fonts::fitText(getSubtitle(i), tile.width - 24.0f, Theme::FONT_CAPTION);
        Fonts::drawText(subtitle, tile.x + 14.0f, tile.y + 71.0f, Theme::FONT_CAPTION, textMuted);
    }
    scroll.endDraw();
    scroll.draw();
}
