#include "ui/screens/AnalyticsScreen.h"

#include <cstdio>

#include "core/Theme.h"
#include "core/Time.h"
#include "models/Post.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float TILE_HEIGHT = 84.0f;
static const float TILE_GAP = 10.0f;
static const float CHART_HEIGHT = 130.0f;
static const float ROW_HEIGHT = 26.0f;
static const float TOP_ROW_HEIGHT = 52.0f;
static const float SECTION_GAP = 26.0f;

// Heights of the parts drawn with drawBreakdown (rows x ROW_HEIGHT).
static float breakdownHeight(std::size_t rows)
{
    return rows * ROW_HEIGHT;
}

AnalyticsScreen::AnalyticsScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      periodDays(7),
      weekChip("7 days", Button::CHIP),
      monthChip("28 days", Button::CHIP),
      introY(0.0f),
      tilesY(0.0f),
      viewsTitleY(0.0f),
      engagementTitleY(0.0f),
      actionsY(0.0f),
      audienceY(0.0f),
      topPostsY(0.0f),
      totalsY(0.0f)
{
    for (int i = 0; i < AnalyticsManager::TOP_POST_COUNT; i++)
    {
        topPostButtons[i] = Button("", Button::TEXT);
    }
    viewsChart.setEmptyText("No views recorded in this period");
    engagementChart.setEmptyText("No likes, comments, shares or saves yet");
    refresh();
}

std::string AnalyticsScreen::getTitle() const
{
    return "Insights";
}

void AnalyticsScreen::onShow()
{
    refresh();   // e.g. back from a post that got new likes
}

void AnalyticsScreen::refresh()
{
    AppServices& app = services();
    stats = app.analytics.getCreatorStats(app.me(), periodDays, Time::now());
    weekChip.setSelected(periodDays == 7);
    monthChip.setSelected(periodDays == 28);
    viewsChart.setData(stats.dailyViews, stats.dayLabels, "view", "views");
    engagementChart.setData(stats.dailyEngagements, stats.dayLabels, "engagement", "engagements");
}

void AnalyticsScreen::layout(Rectangle area)
{
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;

    introY = y;
    y += 26.0f;
    weekChip.setBounds({ x, y, 76.0f, Theme::BUTTON_HEIGHT_SMALL });
    monthChip.setBounds({ x + 84.0f, y, 84.0f, Theme::BUTTON_HEIGHT_SMALL });
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_M;

    tilesY = y;
    y += TILE_HEIGHT * 2.0f + TILE_GAP + SECTION_GAP;

    viewsTitleY = y;
    viewsChart.setBounds({ x, y + 26.0f, width, CHART_HEIGHT });
    y += 26.0f + CHART_HEIGHT + SECTION_GAP;

    engagementTitleY = y;
    engagementChart.setBounds({ x, y + 26.0f, width, CHART_HEIGHT });
    y += 26.0f + CHART_HEIGHT + SECTION_GAP;

    actionsY = y;
    y += 26.0f + breakdownHeight(4) + SECTION_GAP;

    // Audience: a line, the account types, the follower split, the sources
    // and the busiest hour.
    audienceY = y;
    y += 26.0f + 22.0f + breakdownHeight(stats.audienceTypes.size()) + 12.0f + 40.0f +
         breakdownHeight(3) + 26.0f + SECTION_GAP;

    topPostsY = y;
    y += 26.0f;
    for (int i = 0; i < AnalyticsManager::TOP_POST_COUNT; i++)
    {
        bool used = static_cast<std::size_t>(i) < stats.topPostIds.size();
        topPostButtons[i].setVisible(used);
        topPostButtons[i].setBounds({ x, y, width, TOP_ROW_HEIGHT - 4.0f });
        if (used)
        {
            y += TOP_ROW_HEIGHT;
        }
    }
    if (stats.topPostIds.empty())
    {
        y += 24.0f;
    }
    y += SECTION_GAP;

    totalsY = y;
    y += 26.0f + 44.0f + Theme::SPACE_XL;
    scroll.setContentHeight(y - scroll.getContentTop());
}

void AnalyticsScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    layout(area);
    // Asked every frame, so a theme change (T1) repaints the charts at once.
    const Theme& theme = Theme::current();
    viewsChart.setColour(Widget::toRaylib(theme.getLink()));
    engagementChart.setColour(Widget::toRaylib(theme.getAccent()));

    scroll.beginInput();
    weekChip.update();
    monthChip.update();
    viewsChart.update();
    engagementChart.update();
    for (int i = 0; i < AnalyticsManager::TOP_POST_COUNT; i++)
    {
        topPostButtons[i].update();
    }
    scroll.endInput();

    if (weekChip.wasClicked() && periodDays != 7)
    {
        periodDays = 7;
        refresh();
        return;
    }
    if (monthChip.wasClicked() && periodDays != 28)
    {
        periodDays = 28;
        refresh();
        return;
    }
    for (int i = 0; i < AnalyticsManager::TOP_POST_COUNT; i++)
    {
        if (topPostButtons[i].wasClicked() && static_cast<std::size_t>(i) < stats.topPostIds.size())
        {
            openPost(stats.topPostIds[static_cast<std::size_t>(i)]);
            return;
        }
    }
}

// One stat tile: the label, a big number and the change underneath.
void AnalyticsScreen::drawTile(Rectangle tile, const std::string& label, const std::string& value,
                               const std::string& change, int changePercent) const
{
    const Theme& theme = Theme::current();
    UiDraw::card(tile, static_cast<float>(Theme::RADIUS_CARD));
    Fonts::drawText(label, tile.x + 14.0f, tile.y + 12.0f, Theme::FONT_META, Widget::toRaylib(theme.getTextMuted()));
    Fonts::drawTitle(value, tile.x + 14.0f, tile.y + 32.0f, Theme::FONT_TITLE + 2, Widget::toRaylib(theme.getTextMain()));
    // The change is TEXT (with a + or -), never colour alone.
    Color changeColour = Widget::toRaylib(theme.getTextMuted());
    if (changePercent > 0)
    {
        changeColour = Widget::toRaylib(theme.getSuccess());
    }
    else if (changePercent < 0)
    {
        changeColour = Widget::toRaylib(theme.getDanger());
    }
    Fonts::drawText(Fonts::fitText(change, tile.width - 28.0f, Theme::FONT_FINE), tile.x + 14.0f,
                    tile.y + tile.height - 22.0f, Theme::FONT_FINE, changeColour);
}

// "1 view" / "3 views": the number with the right word.
static std::string countText(int count, const std::string& one, const std::string& many)
{
    return std::to_string(count) + " " + (count == 1 ? one : many);
}

// "+12% vs previous 7 days" / "Same as previous 7 days".
static std::string changeText(int percent, int days)
{
    std::string period = "previous " + std::to_string(days) + " days";
    if (percent == 0)
    {
        return "Same as " + period;
    }
    return (percent > 0 ? "+" : "") + std::to_string(percent) + "% vs " + period;
}

float AnalyticsScreen::drawBreakdown(float x, float y, float width, const DynamicArray<std::string>& names,
                                     const DynamicArray<int>& counts, Color colour) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color track = Widget::toRaylib(theme.getHairline());
    int largest = 0;
    for (std::size_t i = 0; i < counts.size(); i++)
    {
        largest = counts[i] > largest ? counts[i] : largest;
    }
    float nameWidth = 96.0f;
    float valueWidth = 44.0f;
    float barWidth = width - nameWidth - valueWidth;
    for (std::size_t i = 0; i < names.size(); i++)
    {
        float rowY = y + i * ROW_HEIGHT;
        Fonts::drawText(Fonts::fitText(names[i], nameWidth - 8.0f, Theme::FONT_META), x, rowY + 3.0f,
                        Theme::FONT_META, textMain);
        Rectangle back = { x + nameWidth, rowY + 7.0f, barWidth, 8.0f };
        Widget::drawRoundedRect(back, 4.0f, UiDraw::fade(track, 0.7f));
        if (largest > 0 && counts[i] > 0)
        {
            float filled = barWidth * counts[i] / static_cast<float>(largest);
            Widget::drawRoundedRect({ back.x, back.y, filled < 8.0f ? 8.0f : filled, back.height }, 4.0f, colour);
        }
        std::string value = std::to_string(counts[i]);
        Fonts::drawText(value, x + width - Fonts::measureWidth(value, Theme::FONT_META, true), rowY + 3.0f,
                        Theme::FONT_META, textMain, true);
    }
    return names.size() * ROW_HEIGHT;
}

void AnalyticsScreen::draw(Rectangle area) const
{
    AppServices& app = services();
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    Color link = Widget::toRaylib(theme.getLink());
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;

    scroll.beginDraw();
    Fonts::drawText("Your reach, from activity recorded in FASTagram.", x, introY, Theme::FONT_META, textMuted);
    weekChip.draw();
    monthChip.draw();

    // --- The four stat tiles ---
    float half = (width - TILE_GAP) / 2.0f;
    Rectangle tile1 = { x, tilesY, half, TILE_HEIGHT };
    Rectangle tile2 = { x + half + TILE_GAP, tilesY, half, TILE_HEIGHT };
    Rectangle tile3 = { x, tilesY + TILE_HEIGHT + TILE_GAP, half, TILE_HEIGHT };
    Rectangle tile4 = { x + half + TILE_GAP, tilesY + TILE_HEIGHT + TILE_GAP, half, TILE_HEIGHT };
    int viewChange = CreatorStats::changePercent(stats.previousViews, stats.views);
    drawTile(tile1, "Views", std::to_string(stats.views), changeText(viewChange, periodDays), viewChange);

    char rate[16];
    std::snprintf(rate, sizeof(rate), "%.1f%%", stats.engagementRate);
    int engagementChange = CreatorStats::changePercent(stats.previousEngagements, stats.engagements);
    drawTile(tile2, "Engagement rate", stats.views == 0 ? "-" : std::string(rate),
             countText(stats.engagements, "engagement", "engagements"), engagementChange);

    int netFollowers = stats.newFollowers - stats.lostFollowers;
    std::string followerChange = (netFollowers > 0 ? "+" : "") + std::to_string(netFollowers) + " this period (" +
                                 std::to_string(stats.newFollowers) + " new, " + std::to_string(stats.lostFollowers) +
                                 " left)";
    drawTile(tile3, "Followers", std::to_string(stats.followerCount), followerChange, netFollowers);
    int visitChange = CreatorStats::changePercent(stats.previousProfileVisits, stats.profileVisits);
    drawTile(tile4, "Profile visits", std::to_string(stats.profileVisits), changeText(visitChange, periodDays),
             visitChange);

    // --- Charts (one scale each; the title names the series) ---
    drawSectionTitle("Views per day", x, viewsTitleY);
    viewsChart.draw();
    drawSectionTitle("Engagement per day", x, engagementTitleY);
    engagementChart.draw();

    // --- What people did ---
    drawSectionTitle("What people did", x, actionsY);
    DynamicArray<std::string> actionNames;
    DynamicArray<int> actionCounts;
    actionNames.push_back("Likes");    actionCounts.push_back(stats.likes);
    actionNames.push_back("Comments"); actionCounts.push_back(stats.comments);
    actionNames.push_back("Shares");   actionCounts.push_back(stats.shares);
    actionNames.push_back("Saves");    actionCounts.push_back(stats.saves);
    drawBreakdown(x, actionsY + 26.0f, width, actionNames, actionCounts, Widget::toRaylib(theme.getAccent()));

    // --- Audience ---
    drawSectionTitle("Audience", x, audienceY);
    float y = audienceY + 26.0f;
    std::string reach = std::to_string(stats.uniqueViewers) +
                        (stats.uniqueViewers == 1 ? " person" : " people") + " saw your posts";
    Fonts::drawText(reach, x, y, Theme::FONT_BODY, textMain);
    y += 22.0f;
    y += drawBreakdown(x, y, width, stats.audienceTypes, stats.audienceCounts, link);
    y += 12.0f;

    // Followers or not: one split bar with both numbers written out.
    int allViews = stats.viewsFromFollowers + stats.viewsFromOthers;
    Rectangle split = { x, y, width, 10.0f };
    Widget::drawRoundedRect(split, 5.0f, UiDraw::fade(Widget::toRaylib(theme.getHairline()), 0.7f));
    if (allViews > 0 && stats.viewsFromFollowers > 0)
    {
        float part = width * stats.viewsFromFollowers / static_cast<float>(allViews);
        Widget::drawRoundedRect({ x, y, part < 10.0f ? 10.0f : part, 10.0f }, 5.0f, link);
    }
    std::string splitText = std::to_string(stats.viewsFromFollowers) + " views from followers, " +
                            std::to_string(stats.viewsFromOthers) + " from others";
    Fonts::drawText(splitText, x, y + 16.0f, Theme::FONT_META, textMuted);
    y += 40.0f;

    DynamicArray<std::string> sourceNames;
    DynamicArray<int> sourceCounts;
    sourceNames.push_back("Feed");      sourceCounts.push_back(stats.viewsBySource[AnalyticsRecord::FEED]);
    sourceNames.push_back("Post page"); sourceCounts.push_back(stats.viewsBySource[AnalyticsRecord::POST_SCREEN]);
    sourceNames.push_back("Reels");     sourceCounts.push_back(stats.viewsBySource[AnalyticsRecord::REEL]);
    y += drawBreakdown(x, y, width, sourceNames, sourceCounts, link);
    std::string busiest = "Most active time: none yet";
    if (stats.busiestHour >= 0)
    {
        char hours[32];
        std::snprintf(hours, sizeof(hours), "%02d:00 - %02d:00", stats.busiestHour, (stats.busiestHour + 1) % 24);
        busiest = "Most active time: " + std::string(hours);
    }
    Fonts::drawText(busiest, x, y + 4.0f, Theme::FONT_META, textMuted);

    // --- Top posts ---
    drawSectionTitle("Top posts", x, topPostsY);
    if (stats.topPostIds.empty())
    {
        Fonts::drawText("No views or engagement on your posts in this period.", x, topPostsY + 26.0f,
                        Theme::FONT_META, textMuted);
    }
    for (std::size_t i = 0; i < stats.topPostIds.size() && static_cast<int>(i) < AnalyticsManager::TOP_POST_COUNT; i++)
    {
        const Button& row = topPostButtons[i];
        Rectangle box = row.getBounds();
        if (row.isHovered())
        {
            Widget::drawRoundedRect(box, 10.0f, Widget::toRaylib(theme.getPrimarySoft()));
        }
        Post* post = app.posts.findPost(stats.topPostIds[i]);
        std::string text = post == nullptr ? "(post removed)" : post->getShortText();
        Fonts::drawText(std::to_string(i + 1), box.x + 8.0f, box.y + 15.0f, Theme::FONT_BODY, textMuted, true);
        Fonts::drawText(Fonts::fitText(text, box.width - 44.0f, Theme::FONT_BODY), box.x + 30.0f, box.y + 6.0f,
                        Theme::FONT_BODY, textMain);
        std::string numbers = countText(stats.topPostViews[i], "view", "views") + " - " +
                              countText(stats.topPostEngagements[i], "engagement", "engagements");
        Fonts::drawText(numbers, box.x + 30.0f, box.y + 26.0f, Theme::FONT_META, textMuted);
    }

    // --- All time ---
    drawSectionTitle("All time", x, totalsY);
    std::string line1 = countText(stats.postCount, "post", "posts") + " - " +
                        countText(stats.followerCount, "follower", "followers");
    std::string line2 = countText(stats.totalLikes, "like", "likes") + " - " +
                        countText(stats.totalComments, "comment", "comments") + " - " +
                        countText(stats.totalSaves, "save", "saves");
    Fonts::drawText(line1, x, totalsY + 26.0f, Theme::FONT_BODY, textMain);
    Fonts::drawText(line2, x, totalsY + 48.0f, Theme::FONT_BODY, textMain);

    scroll.endDraw();
    scroll.draw();
}
