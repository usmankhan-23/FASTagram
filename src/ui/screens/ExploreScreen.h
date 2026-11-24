#pragma once

#include <string>
#include <vector>

#include "ui/screens/SampleContent.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// ExploreScreen (screen 03) is the second tab.
//   - Empty search: popular tag chips and a three-column grid of public posts
//     (feature F2). Clicking a tile opens the post.
//   - Typing in the search box: results update as you type (feature Q1)
//     in three groups - people, tags and posts (feature Q2).
//
// Stage 2 searches the sample content. In Stage 3 the SearchEngine service
// does the matching, so no screen contains matching rules of its own.
class ExploreScreen : public Screen
{
public:
    explicit ExploreScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void layoutBrowse(Rectangle area, float y);
    void layoutResults(Rectangle area, float y);
    void findMatches();
    void drawTile(int index) const;

    TextBox searchBox;
    ScrollView scroll;
    std::string lastQuery;

    // Browse mode (empty search)
    Button tagChips[SampleContent::TAG_COUNT];
    std::vector<PostCard> posts;      // the sample posts, for the tiles
    std::vector<Button> tiles;        // invisible buttons over the tiles
    float tagsTitleY;
    float gridTitleY;

    // Results mode (something typed)
    std::vector<int> matchingPeople;
    std::vector<int> matchingTags;
    std::vector<int> matchingPosts;
    std::vector<Button> personRows;
    std::vector<Button> postRows;
    float peopleTitleY;
    float tagsResultTitleY;
    float postsTitleY;
};
