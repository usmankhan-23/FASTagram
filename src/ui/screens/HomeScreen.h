#pragma once

#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// HomeScreen (screen 02) is the first tab: the feed (feature F1).
//   - The pinned notice is always at the top (feature X2).
//   - Below it, posts of every kind are drawn by ONE loop through PostCard
//     objects; the loop never checks which kind a post is.
//   - Three sort buttons choose the order (feature F4): Newest, Most liked,
//     or Following only.
//
// Stage 2 shows the sample posts. In Stage 3 the posts come from the
// PostManager, and the sort order becomes a small functor object.
class HomeScreen : public Screen
{
public:
    explicit HomeScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    bool showsLogo() const override;
    void addTopBarActions(TopBar& bar) const override;   // paper plane -> messages (M1)
    void onTopBarAction(int slot) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    enum SortMode { NEWEST = 0, MOST_LIKED = 1, FOLLOWING = 2 };

    void rebuildOrder();
    bool comesBefore(int first, int second) const;

    ScrollView scroll;
    Button sortButtons[3];
    int sortMode;

    // All sample posts, and the order (indexes into "cards") to show them in.
    std::vector<PostCard> cards;
    std::vector<int> order;
    int pinnedNotice;      // index of the pinned notice in "cards" (-1 if none)

    float sortRowY;
    float sortTitleY;
};
