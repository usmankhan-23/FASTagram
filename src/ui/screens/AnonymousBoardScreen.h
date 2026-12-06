#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ChoiceChips.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// AnonymousBoardScreen - anonymous campus posts. Anyone can write one (a
// topic and up to 280 characters); the name is never shown - the cards say
// "Anonymous" and link to no profile. The posts are liked and commented
// like any other post (the author's own comments say "Anonymous (author)").
// Each card has "Report"; admins also get "Review" (the moderation queue).
// The posting limits and text rules are the ModerationManager's.
class AnonymousBoardScreen : public Screen
{
public:
    explicit AnonymousBoardScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();
    bool isAdmin() const;
    void publish();

    ScrollView scroll;
    TextBox postBox;
    ChoiceChips topicChips;     // the new post's topic
    Button postButton;
    ChoiceChips filterChips;    // "All" + topics
    DynamicArray<PostCard> cards;
    DynamicArray<Button> reportButtons;   // one per card (hidden on your own posts)
    float introY;
    float composerTitleY;
    float filterTitleY;
    float listTop;
};
