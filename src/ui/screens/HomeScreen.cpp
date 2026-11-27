#include "ui/screens/HomeScreen.h"

#include "core/Theme.h"
#include "services/FollowingOnlyOrder.h"
#include "services/MostLikedOrder.h"
#include "services/NewestFirstOrder.h"
#include "ui/screens/CampusScreen.h"
#include "ui/screens/ChatListScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Easing.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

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
}

void HomeScreen::onTopBarAction(int slot)
{
    if (slot == 0)
    {
        manager.push(new ChatListScreen(manager));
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
    std::vector<PostCard> oldCards = cards;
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
    std::vector<Post*> feed = app.posts.getHomeFeed(app.me(), *orders[selectedOrder]);
    for (std::size_t i = 0; i < feed.size(); i++)
    {
        PostCard card;
        fillCard(card, *feed[i]);
        cards.push_back(card);
    }

    for (std::size_t i = 0; i < cards.size(); i++)
    {
        for (std::size_t j = 0; j < oldCards.size(); j++)
        {
            if (oldCards[j].getPostId() == cards[i].getPostId())
            {
                cards[i].copyMotionFrom(oldCards[j]);
                break;
            }
        }
    }
}

void HomeScreen::layoutAll(Rectangle area)
{
    // Sort chips, then every card below the previous one.
    float y = scroll.getContentTop() + Theme::SPACE_M;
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
    layoutAll(area);

    // Input (only inside the visible part of the scroll view).
    scroll.beginInput();
    for (int i = 0; i < ORDER_COUNT; i++)
    {
        sortButtons[i].update();
    }
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        cards[i].update();
    }
    scroll.endInput();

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
}

void HomeScreen::draw(Rectangle area) const
{
    scroll.beginDraw();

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
