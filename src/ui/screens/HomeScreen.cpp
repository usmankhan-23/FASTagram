#include "ui/screens/HomeScreen.h"

#include "core/Theme.h"
#include "services/FollowingOnlyOrder.h"
#include "services/MostLikedOrder.h"
#include "services/NewestFirstOrder.h"
#include "ui/screens/CampusHubScreen.h"
#include "ui/screens/CampusScreen.h"
#include "ui/screens/ChatListScreen.h"
#include "ui/screens/ReelsScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StoryComposerScreen.h"
#include "ui/screens/StoryViewerScreen.h"
#include "ui/widgets/Easing.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float REEL_TILE_WIDTH = 96.0f;    // B1: the Reels strip
static const float REEL_TILE_HEIGHT = 156.0f;
static const std::size_t MAX_REEL_TILES = 6;
static const float CARD_GAP = 0.0f;           // posts are separated by a hairline, not a gap

// Entrance motion (see startEntrance).
static const float ENTRANCE_SECONDS = 0.35f;  // one card's fade and rise
static const float ENTRANCE_STAGGER = 0.06f;  // delay between one card and the next
static const float ENTRANCE_RISE = 18.0f;     // pixels each card rises
static const std::size_t ENTRANCE_MAX_CARDS = 6;   // later cards are off-screen anyway

HomeScreen::HomeScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      selectedOrder(0),
      hasPinnedNotice(false),
      sortTitleY(0.0f),
      seeAllReelsButton("See all", Button::TEXT),
      reelsTitleY(0.0f),
      entranceSeconds(-1.0f),
      entrancePlayed(false)
{
    // F4: the orders are small functor objects; the feed holds whichever
    // one is chosen and gives it to the PostManager.
    orders[0] = new NewestFirstOrder();
    orders[1] = new MostLikedOrder();
    orders[2] = new FollowingOnlyOrder();
    for (int i = 0; i < ORDER_COUNT; i++)
    {
        sortButtons[i] = Button(orders[i]->getName(), Button::CHIP);
    }
    sortButtons[0].setSelected(true);
    refresh();
}

HomeScreen::~HomeScreen()
{
    for (int i = 0; i < ORDER_COUNT; i++)
    {
        delete orders[i];   // deleted through FeedOrder* - its destructor is virtual
    }
}

std::string HomeScreen::getTitle() const
{
    return "Home";
}

bool HomeScreen::showsLogo() const
{
    return true;
}

void HomeScreen::addTopBarActions(TopBar& bar) const
{
    bar.setIconAction(0, Icons::SEND, "Messages");
    bar.setIconAction(1, Icons::MEGAPHONE, "Campus: events, marketplace, study rooms and more");
}

void HomeScreen::onTopBarAction(int slot)
{
    if (slot == 0)
    {
        manager.push(new ChatListScreen(manager));
    }
    else if (slot == 1)
    {
        manager.push(new CampusHubScreen(manager));
    }
}

// Coming back to Home (for example after publishing a post) refreshes the
// feed and shows it from the top.
void HomeScreen::onShow()
{
    refresh();
    scroll.scrollToTop();

    // The entrance plays on the first load only, not every time you come back.
    if (!entrancePlayed)
    {
        startEntrance();
        entrancePlayed = true;
    }
}

void HomeScreen::startEntrance()
{
    entranceSeconds = 0.0f;
}

// How far card number cardIndex is in its entrance (1 = finished).
float HomeScreen::entranceProgress(std::size_t cardIndex) const
{
    if (entranceSeconds < 0.0f)
    {
        return 1.0f;
    }
    std::size_t place = cardIndex;
    if (place > ENTRANCE_MAX_CARDS)
    {
        place = ENTRANCE_MAX_CARDS;
    }
    float ownTime = entranceSeconds - place * ENTRANCE_STAGGER;
    return Easing::easeOutCubic(ownTime / ENTRANCE_SECONDS);
}

void HomeScreen::refresh()
{
    AppServices& app = services();

    // Keep the old cards for a moment, so the new ones can continue their
    // animations (e.g. the heart pop after a like). This copy is made only
    // when the feed is rebuilt, never every frame.
    DynamicArray<PostCard> oldCards = cards;
    cards.clear();

    // X2: the newest notice is pinned above the feed.
    Post* notice = app.posts.getPinnedNotice(app.me());
    hasPinnedNotice = notice != nullptr;
    if (notice != nullptr)
    {
        PostCard card;
        fillCard(card, *notice);
        cards.push_back(card);
    }

    // F1 + F4: the feed in the chosen order (visibility is checked inside).
    DynamicArray<Post*> feed = app.posts.getHomeFeed(app.me(), *orders[selectedOrder]);
    for (std::size_t i = 0; i < feed.size(); i++)
    {
        PostCard card;
        fillCard(card, *feed[i]);
        cards.push_back(card);
    }

    keepCardMotion(cards, oldCards);   // continue running animations (see Screen.h)

    // B1: the Reels strip (the same visibility rule as the Reels screen).
    reelIds.clear();
    reelThumbnails.clear();
    reelLengths.clear();
    reelTiles.clear();
    DynamicArray<Post*> reels = app.posts.getReels(app.me());
    for (std::size_t i = 0; i < reels.size() && i < MAX_REEL_TILES; i++)
    {
        reelIds.push_back(reels[i]->getId());
        reelThumbnails.push_back(reels[i]->getVideo()->getThumbnailName());
        reelLengths.push_back(reels[i]->getVideo()->getDurationLabel());
        reelTiles.push_back(Button("", Button::TEXT));
    }
}

void HomeScreen::layoutAll(Rectangle area)
{
    // Sort chips, then every card below the previous one.
    float y = scroll.getContentTop();
    storyRow.setBounds({ area.x, y, area.width, static_cast<float>(StoryRow::ROW_HEIGHT) });
    storyRow.setClipArea(area);
    y += StoryRow::ROW_HEIGHT + Theme::SPACE_S;

    // B1: as many reel tiles as fit across (hidden when there are none).
    if (!reelIds.empty())
    {
        y += Theme::SPACE_S;
        reelsTitleY = y;
        float seeAllWidth = Fonts::measureWidth("See all", Theme::FONT_CAPTION + 1, true) + 16.0f;
        seeAllReelsButton.setBounds({ area.x + area.width - Theme::SPACE_L - seeAllWidth, y - 4.0f, seeAllWidth, 22.0f });
        y += 22.0f;
        float tileX = area.x + Theme::SPACE_L;
        for (std::size_t i = 0; i < reelTiles.size(); i++)
        {
            bool fits = tileX + REEL_TILE_WIDTH <= area.x + area.width - Theme::SPACE_L;
            reelTiles[i].setBounds({ tileX, y, fits ? REEL_TILE_WIDTH : 0.0f, fits ? REEL_TILE_HEIGHT : 0.0f });
            tileX += REEL_TILE_WIDTH + Theme::SPACE_S;
        }
        y += REEL_TILE_HEIGHT + Theme::SPACE_M;
    }
    sortTitleY = y;
    y += 22.0f;
    float chipX = area.x + Theme::SPACE_L;
    for (int i = 0; i < ORDER_COUNT; i++)
    {
        float chipWidth = Fonts::measureWidth(sortButtons[i].getText(), Theme::FONT_CAPTION + 1) + 32.0f;
        sortButtons[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_M;

    for (std::size_t i = 0; i < cards.size(); i++)
    {
        // During the entrance a card starts a little lower and rises into place.
        float rise = (1.0f - entranceProgress(i)) * ENTRANCE_RISE;
        float height = cards[i].layoutCard(area.x, y + rise, area.width);
        y += height + CARD_GAP;
    }
    scroll.setContentHeight(y - scroll.getContentTop());
}

void HomeScreen::update(Rectangle area)
{
    if (entranceSeconds >= 0.0f)
    {
        entranceSeconds += GetFrameTime();
        float total = ENTRANCE_SECONDS + ENTRANCE_MAX_CARDS * ENTRANCE_STAGGER;
        if (entranceSeconds > total)
        {
            entranceSeconds = -1.0f;   // finished
        }
    }

    scroll.setBounds(area);
    scroll.update();
    refreshStoryRow();
    layoutAll(area);

    // Input (only inside the visible part of the scroll view).
    scroll.beginInput();
    storyRow.update();
    seeAllReelsButton.update();
    for (std::size_t i = 0; i < reelTiles.size(); i++)
    {
        reelTiles[i].update();
    }
    for (int i = 0; i < ORDER_COUNT; i++)
    {
        sortButtons[i].update();
    }
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        cards[i].update();
    }
    scroll.endInput();

    // S1: "+" opens the story composer; a circle opens the viewer.
    if (storyRow.wasAddClicked())
    {
        manager.push(new StoryComposerScreen(manager));
        return;
    }
    if (storyRow.getClickedAccount() != -1)
    {
        openStoriesOf(storyRow.getClickedAccount());
        return;
    }

    // B1: a reel tile opens the Reels screen at that reel.
    if (!reelIds.empty() && seeAllReelsButton.wasClicked())
    {
        manager.push(new ReelsScreen(manager, reelIds[0]));
        return;
    }
    for (std::size_t i = 0; i < reelTiles.size(); i++)
    {
        if (reelTiles[i].wasClicked())
        {
            manager.push(new ReelsScreen(manager, reelIds[i]));
            return;
        }
    }

    for (int i = 0; i < ORDER_COUNT; i++)
    {
        if (sortButtons[i].wasClicked() && selectedOrder != i)
        {
            selectedOrder = i;
            for (int j = 0; j < ORDER_COUNT; j++)
            {
                sortButtons[j].setSelected(j == i);
            }
            refresh();
            scroll.scrollToTop();
            startEntrance();   // the newly ordered feed comes in like on first load
            layoutAll(area);
            return;
        }
    }

    bool changed = false;
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        // The pinned notice opens the campus board (handbook section 2).
        if (cards[i].wasBodyClicked())
        {
            manager.push(new CampusScreen(manager));
        }
        if (handleCard(cards[i]))
        {
            changed = true;
        }
    }
    if (changed)
    {
        refresh();
        layoutAll(area);
    }
    recordFeedViews(area);
}

// Creator analytics: a feed card counts as VIEWED once at least half of it
// is on the screen. The AnalyticsManager counts the same person and post
// only once per 30 minutes, so asking every frame is safe.
void HomeScreen::recordFeedViews(Rectangle area)
{
    AppServices& app = services();
    Time now = Time::now();
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        Rectangle box = cards[i].getBounds();
        float top = box.y > area.y ? box.y : area.y;
        float bottom = box.y + box.height < area.y + area.height ? box.y + box.height : area.y + area.height;
        if (box.height > 0.0f && bottom - top >= box.height / 2.0f)
        {
            app.analytics.recordView(app.me(), cards[i].getPostId(), AnalyticsRecord::FEED, now);
        }
    }
}

void HomeScreen::draw(Rectangle area) const
{
    scroll.beginDraw();

    // The story row clips itself (and so ends the scroll view's clipping):
    // clipping is switched on again straight after.
    storyRow.draw();
    scroll.beginDraw();
    Rectangle rowArea = storyRow.getBounds();
    UiDraw::hairline(rowArea.x, rowArea.y + rowArea.height + Theme::SPACE_S / 2.0f, rowArea.width);

    // B1: the Reels strip.
    if (!reelIds.empty())
    {
        drawSectionTitle("REELS", area.x + Theme::SPACE_L, reelsTitleY);
        Rectangle seeAll = seeAllReelsButton.getBounds();
        Fonts::drawText("See all", seeAll.x + 8.0f, seeAll.y + 4.0f, Theme::FONT_CAPTION + 1,
                        Widget::toRaylib(Theme::current().getLink()), true);
        for (std::size_t i = 0; i < reelTiles.size(); i++)
        {
            Rectangle tile = reelTiles[i].getBounds();
            if (tile.width <= 0.0f)
            {
                continue;   // did not fit across
            }
            TextureCache::drawPicture(reelThumbnails[i], tile);
            UiDraw::videoMark(tile, reelLengths[i]);
            if (reelTiles[i].isHovered())
            {
                DrawRectangleRec(tile, Color{ 255, 255, 255, 40 });
            }
        }
    }

    drawSectionTitle("SORT FEED", area.x + Theme::SPACE_L, sortTitleY);
    for (int i = 0; i < ORDER_COUNT; i++)
    {
        sortButtons[i].draw();
    }

    // ONE loop draws every kind of post (feature F1).
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        Rectangle cardArea = cards[i].getBounds();
        // Only draw cards that are at least partly visible.
        if (cardArea.y + cardArea.height >= area.y && cardArea.y <= area.y + area.height)
        {
            cards[i].draw();

            // Fade-in: a layer in the page colour on top of the card that
            // becomes fully transparent as the card's entrance finishes.
            float shown = entranceProgress(i);
            if (shown < 1.0f)
            {
                DrawRectangleRec(cardArea, Widget::toRaylib(Theme::current().getBackground(), 1.0f - shown));
            }
        }
    }

    bool feedEmpty = cards.empty() || (hasPinnedNotice && cards.size() == 1);
    if (feedEmpty)
    {
        Rectangle emptyArea = area;
        if (!cards.empty())
        {
            Rectangle notice = cards[0].getBounds();
            emptyArea.y = notice.y + notice.height;
            emptyArea.height = area.y + area.height - emptyArea.y;
        }
        drawEmptyState(emptyArea, Icons::USERS, "Nothing here yet",
                       "Follow people or share your first post to fill your feed.");
    }

    scroll.endDraw();
    scroll.draw();
}

// S1: "Your story" first, then the people with active stories the viewer
// may see (the StoryManager decides who and in which order - unseen first).
void HomeScreen::refreshStoryRow()
{
    AppServices& app = services();
    Time now = Time::now();
    storyRow.clear();
    storyOwners.clear();

    Account* me = app.users.findAccount(app.me());
    std::string myName = me == nullptr ? "You" : me->getDisplayName();
    std::string myAvatar = me == nullptr ? "" : me->getAvatarName();
    // Your own live story gets the coloured ring (as on your profile): there
    // is no "seen" state for your own stories, the ring just says it is live.
    bool myStoryActive = app.stories.hasActiveStory(app.me(), now);
    storyRow.addEntry(app.me(), myName, myAvatar, myStoryActive, myStoryActive);

    DynamicArray<int> owners = app.stories.getStoryRowOwners(app.me(), now);
    for (std::size_t i = 0; i < owners.size(); i++)
    {
        storyOwners.push_back(owners[i]);
        if (owners[i] == app.me())
        {
            continue;   // already the first circle
        }
        Account* owner = app.users.findAccount(owners[i]);
        if (owner == nullptr)
        {
            continue;
        }
        storyRow.addEntry(owners[i], owner->getDisplayName(), owner->getAvatarName(), true,
                          app.stories.hasUnseenStories(owners[i], app.me(), now));
    }
}

// Opens the viewer at this person; it then moves on through the row.
void HomeScreen::openStoriesOf(int accountId)
{
    DynamicArray<int> order;
    std::size_t start = 0;
    for (std::size_t i = 0; i < storyOwners.size(); i++)
    {
        if (storyOwners[i] == accountId)
        {
            start = order.size();
        }
        order.push_back(storyOwners[i]);
    }
    if (order.empty())
    {
        manager.showToast("This story is no longer available.");
        return;
    }
    manager.push(new StoryViewerScreen(manager, order, start));
}
