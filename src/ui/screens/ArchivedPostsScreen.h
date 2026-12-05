#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// ArchivedPostsScreen - feature P9 (archive and pin). Opened from your own
// profile. It shows ONLY your archived posts, as a grid like the profile's.
//
// An archived post is hidden everywhere else (feed, Explore, tags, search,
// profile) but stays in posts.dat. Opening one shows it with the usual post
// screen, whose "..." menu can restore it ("Restore from archive").
//
// The PostManager decides what is archived and who may see it; this screen
// only shows the list it is given.
class ArchivedPostsScreen : public Screen
{
public:
    explicit ArchivedPostsScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();

    ScrollView scroll;
    DynamicArray<PostCard> cards;
    DynamicArray<Button> tiles;   // invisible buttons over the tiles
    float hintY;
};
