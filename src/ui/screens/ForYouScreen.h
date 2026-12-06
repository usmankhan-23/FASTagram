#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "services/Recommendation.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

// ForYouScreen - the recommendations, opened from the "For you" tile in the
// Campus hub. Sections: posts, people, events, marketplace, study rooms.
//
// The RecommendationEngine (services) decides WHAT and WHY; this screen
// only shows the list. Each row shows the item and, under it, the reason
// ("Because you like #robotics", "Sara Ahmed is going"). Clicking a row
// opens the item; people have a Follow button right on the row.
//
// The rows keep only Ids (inside the Recommendation objects). Each frame the
// item is looked up again, so something deleted meanwhile is just skipped.
class ForYouScreen : public Screen
{
public:
    static const int MAX_ROWS = 19;   // 5 posts + 5 people + 3 events + 3 listings + 3 rooms

    explicit ForYouScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();
    void openItem(const Recommendation& item);
    // The item's first line, or "" if it no longer exists.
    std::string describe(const Recommendation& item, std::string& secondLine) const;

    DynamicArray<Recommendation> items;
    ScrollView scroll;
    Button rows[MAX_ROWS];
    Button followButtons[MAX_ROWS];   // only used on people rows
    Avatar avatars[MAX_ROWS];         // only used on people rows
    DynamicArray<float> headerYs;     // section titles: y and ...
    DynamicArray<int> headerKinds;    // ... which kind
    float introY;
};
