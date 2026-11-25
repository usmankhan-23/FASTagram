#pragma once

#include <vector>

#include "services/FeedOrder.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// HomeScreen (screen 02) is the first tab: the feed (feature F1).
//   - The newest campus notice is pinned at the top (feature X2).
//   - Below it, the posts of followed accounts and your own, of every
//     kind, are drawn by ONE loop through PostCard objects; the loop never
//     checks which kind a post is.
//   - Three chips choose the order (feature F4). Each order is a FUNCTOR
//     object (FeedOrder); the feed just hands the chosen one to the
//     PostManager, so a new order never changes this screen.
//
// OWNERSHIP: the three FeedOrder objects are created with "new" in the
// constructor and deleted in the destructor. The screen keeps COPIES of
// the post data in its cards (never Post pointers), so a post deleted
// elsewhere can never leave a dangling pointer here.
class HomeScreen : public Screen
{
public:
    explicit HomeScreen(ScreenManager& screenManager);
    ~HomeScreen() override;

    std::string getTitle() const override;
    bool showsLogo() const override;
    void addTopBarActions(TopBar& bar) const override;   // paper plane -> messages (M1)
    void onTopBarAction(int slot) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int ORDER_COUNT = 3;

    void refresh();                  // reloads the feed from the PostManager
    void layoutAll(Rectangle area);  // positions the chips and cards

    ScrollView scroll;
    Button sortButtons[ORDER_COUNT];
    FeedOrder* orders[ORDER_COUNT];   // owned
    int selectedOrder;

    std::vector<PostCard> cards;   // the pinned notice (if any) is cards[0]
    bool hasPinnedNotice;

    float sortTitleY;
};
