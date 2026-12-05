#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// ExploreScreen (screen 03) is the second tab.
//   - Empty search: popular tag chips and a three-column grid of public posts
//     (feature F2). Clicking a tile opens the post. The tiles are drawn from
//     the same PostCard view as the feed, so there is one drawing path.
//   - Typing in the search box: results update as you type (feature Q1)
//     in three groups - people, tags and posts (feature Q2).
//   - Q3: with an empty search box, the recent searches are listed. A search
//     is remembered when Enter is pressed or a result is opened (not on
//     every key). Each one can be removed with its x, or all with Clear all.
//   - Q4: "Suggested for you" lists people followed by the people you
//     follow (worked out by the SearchEngine), each with a Follow button.
//
// All matching is done by the SearchEngine service; this screen only asks
// and shows. Private and blocked accounts are filtered by the VisibilityRule
// inside the services (A5, R4).
class ExploreScreen : public Screen
{
public:
    explicit ExploreScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void loadBrowse();      // popular tags + public posts
    void findMatches();     // asks the SearchEngine
    void layoutBrowse(Rectangle area, float y);
    void layoutResults(Rectangle area, float y);
    void rebuildRecentRows();        // Q3: after the history changed
    void rememberCurrentSearch();    // Q3
    void followSuggestion(int index);   // Q4

    TextBox searchBox;
    ScrollView scroll;
    std::string lastQuery;

    // Browse mode (empty search)
    DynamicArray<std::string> popularTags;
    DynamicArray<Button> tagChips;
    DynamicArray<PostCard> gridCards;
    DynamicArray<Button> tiles;        // invisible buttons over the tiles
    float tagsTitleY;
    float gridTitleY;

    // Q3: recent searches (empty search)
    DynamicArray<std::string> recentSearches;
    DynamicArray<Button> recentRows;           // click = search again
    DynamicArray<Button> recentRemoveButtons;  // the x on each row
    Button clearRecentButton;
    float recentTitleY;

    // Q4: suggested people (empty search)
    DynamicArray<int> suggestedIds;
    DynamicArray<int> suggestedCounts;        // how many of your followings follow them
    DynamicArray<Button> suggestionRows;      // click = open the profile
    DynamicArray<Button> suggestionFollowButtons;
    float suggestTitleY;

    // Results mode (something typed)
    DynamicArray<int> matchingPeople;  // account Ids
    DynamicArray<std::string> matchingTags;
    DynamicArray<Button> resultTagChips;
    DynamicArray<PostCard> matchingPosts;
    DynamicArray<Button> personRows;
    DynamicArray<Button> postRows;
    float peopleTitleY;
    float tagsResultTitleY;
    float postsTitleY;
};
