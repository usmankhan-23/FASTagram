#pragma once

#include <string>

#include "services/AnalyticsManager.h"
#include "services/CreatorStats.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/BarChart.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

// AnalyticsScreen ("Insights") - the creator dashboard, opened from your
// own profile. Everything on it comes from AnalyticsManager::getCreatorStats
// (recorded activity) and the managers' current counts - nothing is made up.
//
//   - 7 days / 28 days chips choose the period;
//   - four stat tiles: views, engagement rate, followers, profile visits,
//     each with the change from the period before;
//   - "Views per day" and "Engagement per day" bar charts (two separate
//     charts - one scale each);
//   - what people did (likes, comments, shares, saves), the audience (by
//     account type, followers or not, where views came from, the busiest
//     hour), the top posts (open the post) and all-time totals.
//
// Only the signed-in account's own numbers are ever shown.
class AnalyticsScreen : public Screen
{
public:
    explicit AnalyticsScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();
    void layout(Rectangle area);
    // Rows of "name ---bar--- value"; returns the height used.
    float drawBreakdown(float x, float y, float width, const DynamicArray<std::string>& names,
                        const DynamicArray<int>& counts, Color colour) const;
    void drawTile(Rectangle tile, const std::string& label, const std::string& value,
                  const std::string& change, int changePercent) const;

    int periodDays;
    CreatorStats stats;
    ScrollView scroll;
    Button weekChip;
    Button monthChip;
    BarChart viewsChart;
    BarChart engagementChart;
    Button topPostButtons[AnalyticsManager::TOP_POST_COUNT];

    // Section positions, worked out in layout() and used by draw().
    float introY;
    float tilesY;
    float viewsTitleY;
    float engagementTitleY;
    float actionsY;
    float audienceY;
    float topPostsY;
    float totalsY;
};
