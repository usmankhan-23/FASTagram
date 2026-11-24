#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// TagScreen - the tag page (feature Q2): every post whose caption contains
// a given hashtag. Opened by clicking a #tag in any caption or on Explore.
//
// Stage 2 searches the sample posts. In Stage 3 the same text parser used
// for P6 finds the tags, and the tag index file (tags.txt) answers the lookup.
class TagScreen : public Screen
{
public:
    TagScreen(ScreenManager& screenManager, const std::string& hashtag);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

    // True if "text" contains "tag" as a whole word (ignoring capital letters).
    // Static and public so Explore can use the same rule.
    static bool containsTag(const std::string& text, const std::string& tag);

private:
    std::string tag;
    ScrollView scroll;
    std::vector<PostCard> cards;
    std::vector<int> postIndexes;   // which sample post each card shows
    float headerY;
};
