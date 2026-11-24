#include "ui/screens/HomeScreen.h"

#include "core/Theme.h"
#include "ui/screens/CampusScreen.h"
#include "ui/screens/ChatListScreen.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/Widget.h"

static const float CARD_GAP = 8.0f;

HomeScreen::HomeScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      sortMode(NEWEST),
      pinnedNotice(-1),
      sortRowY(0.0f),
      sortTitleY(0.0f)
{
    const char* sortNames[3] = { "Newest", "Most liked", "Following" };
    for (int i = 0; i < 3; i++)
    {
        sortButtons[i] = Button(sortNames[i], Button::CHIP);
    }
    sortButtons[NEWEST].setSelected(true);

    // Load every sample post into its own card.
    for (int i = 0; i < SampleContent::POST_COUNT; i++)
    {
        PostCard card;
        SampleContent::loadPost(i, card);
        cards.push_back(card);
        if (card.getKind() == PostCard::NOTICE)
        {
            pinnedNotice = i;
        }
    }
    rebuildOrder();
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
    // Names may have changed (Edit profile, feature A4): refresh only the
    // author names, so likes and poll votes made here are kept.
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        PostCard fresh;
        SampleContent::loadPost(static_cast<int>(i), fresh);
        cards[i].setAuthor(fresh.getAuthorName(), fresh.getAccountType());
    }
    rebuildOrder();
    scroll.scrollToTop();
}

// Decides whether post "first" should be shown before post "second" in the
// current sort mode.
bool HomeScreen::comesBefore(int first, int second) const
{
    if (sortMode == MOST_LIKED)
    {
        return cards[first].getLikeCount() > cards[second].getLikeCount();
    }
    // Newest (and Following): fewer minutes ago = newer = earlier in the feed.
    return cards[first].getAgeMinutes() < cards[second].getAgeMinutes();
}

void HomeScreen::rebuildOrder()
{
    order.clear();
    for (int i = 0; i < static_cast<int>(cards.size()); i++)
    {
        if (i == pinnedNotice)
        {
            continue;   // the notice is pinned separately at the top
        }
        // "Following" only keeps posts by people the user follows (and their own).
        if (sortMode == FOLLOWING)
        {
            std::string author = cards[i].getAuthorName();
            if (!SampleContent::isFollowed(author) && author != SampleContent::getCurrentUserName())
            {
                continue;
            }
        }
        order.push_back(i);
    }

    // Insertion sort: take each post and move it left until the post before
    // it should really come first. Simple to follow, and fine for a feed.
    for (std::size_t i = 1; i < order.size(); i++)
    {
        int current = order[i];
        std::size_t position = i;
        while (position > 0 && comesBefore(current, order[position - 1]))
        {
            order[position] = order[position - 1];
            position--;
        }
        order[position] = current;
    }

    // The pinned notice always goes first (feature X2).
    if (pinnedNotice != -1)
    {
        order.insert(order.begin(), pinnedNotice);
    }
}

void HomeScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();

    // Layout: sort buttons, then every card below the previous one.
    float y = scroll.getContentTop() + Theme::SPACE_M;
    sortTitleY = y;
    y += 22.0f;
    sortRowY = y;
    float chipX = area.x + Theme::SPACE_L;
    for (int i = 0; i < 3; i++)
    {
        float chipWidth = Fonts::measureWidth(sortButtons[i].getText(), Theme::FONT_CAPTION + 1) + 32.0f;
        sortButtons[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_M;

    for (std::size_t i = 0; i < order.size(); i++)
    {
        float height = cards[order[i]].layoutCard(area.x, y, area.width);
        y += height + CARD_GAP;
    }
    scroll.setContentHeight(y - scroll.getContentTop());

    // Input (only inside the visible part of the scroll view).
    scroll.beginInput();
    for (int i = 0; i < 3; i++)
    {
        sortButtons[i].update();
    }
    for (std::size_t i = 0; i < order.size(); i++)
    {
        cards[order[i]].update();
    }
    scroll.endInput();

    for (int i = 0; i < 3; i++)
    {
        if (sortButtons[i].wasClicked() && sortMode != i)
        {
            sortMode = i;
            for (int j = 0; j < 3; j++)
            {
                sortButtons[j].setSelected(j == i);
            }
            rebuildOrder();
            scroll.scrollToTop();
        }
    }

    for (std::size_t i = 0; i < order.size(); i++)
    {
        PostCard& card = cards[order[i]];
        if (card.wasOpenRequested())
        {
            manager.push(new PostDetailScreen(manager, order[i]));
        }
        if (card.wasAuthorClicked())
        {
            openAuthor(card.getAuthorName());
        }
        // The pinned notice opens the campus board (handbook section 2).
        if (card.wasBodyClicked())
        {
            manager.push(new CampusScreen(manager));
        }
        openLink(card.getClickedLink());
    }
}

void HomeScreen::draw(Rectangle area) const
{
    scroll.beginDraw();

    drawSectionTitle("SORT FEED", area.x + Theme::SPACE_L, sortTitleY);
    for (int i = 0; i < 3; i++)
    {
        sortButtons[i].draw();
    }

    // ONE loop draws every kind of post (feature F1).
    for (std::size_t i = 0; i < order.size(); i++)
    {
        const PostCard& card = cards[order[i]];
        Rectangle cardArea = card.getBounds();
        // Only draw cards that are at least partly visible.
        if (cardArea.y + cardArea.height >= area.y && cardArea.y <= area.y + area.height)
        {
            card.draw();
        }
    }

    if (order.empty())
    {
        drawEmptyState(area, Icons::USERS, "Nothing here yet",
                       "Follow more people to fill your feed.");
    }

    scroll.endDraw();
    scroll.draw();
}
