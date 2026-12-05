#include "ui/screens/ExploreScreen.h"

#include "core/Theme.h"
#include "core/ErrorState.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/TagScreen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float SEARCH_AREA_HEIGHT = 68.0f;
static const float ROW_HEIGHT = 60.0f;
static const float RECENT_ROW_HEIGHT = 40.0f;   // Q3
static const int SUGGESTION_COUNT = 5;          // Q4
static const float TILE_GAP = 2.0f;
static const int POPULAR_TAG_COUNT = 8;
static const float RESULT_THUMB_SIZE = 44.0f;   // small picture of a post in the search results

ExploreScreen::ExploreScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      searchBox("Search people, posts and #tags"),
      lastQuery(""),
      tagsTitleY(0.0f), gridTitleY(0.0f),
      clearRecentButton("Clear all", Button::TEXT),
      recentTitleY(0.0f),
      suggestTitleY(0.0f),
      peopleTitleY(0.0f), tagsResultTitleY(0.0f), postsTitleY(0.0f)
{
    searchBox.setMaxLength(40);
    loadBrowse();
}

std::string ExploreScreen::getTitle() const
{
    return "Explore";
}

// Posts, names and follows may have changed while another tab was open.
void ExploreScreen::onShow()
{
    loadBrowse();
    findMatches();
}

void ExploreScreen::loadBrowse()
{
    AppServices& app = services();
    rebuildRecentRows();   // Q3

    // Q4: the SearchEngine chooses the suggestions; the screen only shows them.
    suggestedIds = app.search.suggestPeople(app.me(), SUGGESTION_COUNT);
    suggestedCounts.clear();
    suggestionRows.clear();
    suggestionFollowButtons.clear();
    for (std::size_t i = 0; i < suggestedIds.size(); i++)
    {
        suggestedCounts.push_back(app.search.countFollowedByFollowings(app.me(), suggestedIds[i]));
        suggestionRows.push_back(Button("", Button::TEXT));
        suggestionFollowButtons.push_back(Button("Follow", Button::PRIMARY));
    }

    // Popular tags: the tags with the most posts (simple selection: pick the
    // biggest remaining one, eight times).
    // Only tags this viewer can see posts of (private groups, private accounts, ...).
    DynamicArray<std::string> allTags = app.search.findTags("", app.me());
    popularTags.clear();
    while (static_cast<int>(popularTags.size()) < POPULAR_TAG_COUNT && !allTags.empty())
    {
        std::size_t best = 0;
        for (std::size_t i = 1; i < allTags.size(); i++)
        {
            if (app.posts.countPostsWithTag(allTags[i], app.me()) > app.posts.countPostsWithTag(allTags[best], app.me()))
            {
                best = i;
            }
        }
        popularTags.push_back(allTags[best]);
        allTags.erase(allTags.begin() + best);
    }
    tagChips.clear();
    for (std::size_t i = 0; i < popularTags.size(); i++)
    {
        tagChips.push_back(Button("#" + popularTags[i], Button::CHIP));
    }

    // F2: public posts (the PostManager applies the visibility rule).
    DynamicArray<Post*> posts = app.posts.getExplorePosts(app.me());
    gridCards.clear();
    tiles.clear();
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        PostCard card;
        fillCard(card, *posts[i]);
        gridCards.push_back(card);
        tiles.push_back(Button("", Button::TEXT));
    }
}

// Q3: the rows are rebuilt only when the history changes (a Button keeps
// its hover and click state, so it must not be made new on every frame).
void ExploreScreen::rebuildRecentRows()
{
    AppServices& app = services();
    recentSearches = app.search.getRecentSearches(app.me());
    recentRows.clear();
    recentRemoveButtons.clear();
    for (std::size_t i = 0; i < recentSearches.size(); i++)
    {
        recentRows.push_back(Button("", Button::TEXT));
        Button remove("", Button::ICON);
        remove.setIcon(Icons::CLOSE);
        remove.setTooltip("Remove");
        recentRemoveButtons.push_back(remove);
    }
}

// Q4: follow (or ask to follow a private account). The row stays until the
// screen is shown again, with its button showing the new state.
void ExploreScreen::followSuggestion(int index)
{
    AppServices& app = services();
    int id = suggestedIds[index];
    bool following = app.users.follow(app.me(), id);
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    if (following)
    {
        suggestionFollowButtons[index].setText("Following");
        manager.showToast("You now follow " + app.users.getDisplayName(id) + ".");
    }
    else
    {
        suggestionFollowButtons[index].setText("Requested");   // A5 + R6: a private account
        manager.showToast("Follow request sent.");
    }
    suggestionFollowButtons[index].setEnabled(false);
}

// Q3: a search counts when it is submitted or one of its results is opened.
void ExploreScreen::rememberCurrentSearch()
{
    AppServices& app = services();
    app.search.rememberSearch(app.me(), lastQuery);
    rebuildRecentRows();
}

// Features Q1/Q2: the SearchEngine finds the matching people, tags and posts.
void ExploreScreen::findMatches()
{
    AppServices& app = services();
    std::string query = searchBox.getText();
    matchingPeople.clear();
    matchingTags.clear();
    matchingPosts.clear();
    personRows.clear();
    resultTagChips.clear();
    postRows.clear();
    if (query.empty())
    {
        return;
    }

    DynamicArray<Account*> people = app.search.findPeople(query, app.me());
    for (std::size_t i = 0; i < people.size(); i++)
    {
        matchingPeople.push_back(people[i]->getId());
        personRows.push_back(Button("", Button::TEXT));
    }

    matchingTags = app.search.findTags(query, app.me());
    for (std::size_t i = 0; i < matchingTags.size(); i++)
    {
        resultTagChips.push_back(Button("#" + matchingTags[i], Button::CHIP));
    }

    DynamicArray<Post*> posts = app.search.findPosts(query, app.me());
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        PostCard card;
        fillCard(card, *posts[i]);
        matchingPosts.push_back(card);
        postRows.push_back(Button("", Button::TEXT));
    }
}

void ExploreScreen::layoutBrowse(Rectangle area, float y)
{
    float x = area.x + Theme::SPACE_L;
    float right = area.x + area.width - Theme::SPACE_L;
    float width = right - x;

    // Q3: recent searches, each with an x to remove it.
    recentTitleY = y;
    if (!recentRows.empty())
    {
        clearRecentButton.setBounds({ right - 72.0f, y - 6.0f, 72.0f, 26.0f });
        y += 22.0f;
        for (std::size_t i = 0; i < recentRows.size(); i++)
        {
            recentRows[i].setBounds({ x - 8.0f, y, width - 32.0f, RECENT_ROW_HEIGHT });
            recentRemoveButtons[i].setBounds({ right - 34.0f, y + 4.0f, 32.0f, 32.0f });
            y += RECENT_ROW_HEIGHT;
        }
        y += Theme::SPACE_M;
    }

    // Q4: suggested people, a Follow button on the right of each row.
    suggestTitleY = y;
    if (!suggestionRows.empty())
    {
        y += 22.0f;
        for (std::size_t i = 0; i < suggestionRows.size(); i++)
        {
            suggestionRows[i].setBounds({ x - 8.0f, y, width - 96.0f, ROW_HEIGHT });
            suggestionFollowButtons[i].setBounds({ right - 96.0f, y + 14.0f, 96.0f, 32.0f });
            y += ROW_HEIGHT;
        }
        y += Theme::SPACE_M;
    }

    // Tag chips, moving to a new row when the current row is full.
    tagsTitleY = y;
    y += 22.0f;
    float chipX = x;
    for (std::size_t i = 0; i < tagChips.size(); i++)
    {
        float chipWidth = Fonts::measureWidth(tagChips[i].getText(), Theme::FONT_CAPTION + 1) + 28.0f;
        if (chipX + chipWidth > right)
        {
            chipX = x;
            y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_S;
        }
        tagChips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_L;

    // Three-column grid of square tiles across the full width.
    gridTitleY = y;
    y += 24.0f;
    float tileSize = (area.width - TILE_GAP * 2.0f) / 3.0f;
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        int column = static_cast<int>(i % 3);
        int row = static_cast<int>(i / 3);
        tiles[i].setBounds({ area.x + column * (tileSize + TILE_GAP), y + row * (tileSize + TILE_GAP),
                             tileSize, tileSize });
    }
    int rows = static_cast<int>((tiles.size() + 2) / 3);
    y += rows * (tileSize + TILE_GAP) + Theme::SPACE_L;

    scroll.setContentHeight(y - scroll.getContentTop());
}

void ExploreScreen::layoutResults(Rectangle area, float y)
{
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;

    peopleTitleY = y;
    if (!personRows.empty())
    {
        y += 22.0f;
        for (std::size_t i = 0; i < personRows.size(); i++)
        {
            personRows[i].setBounds({ x - 8.0f, y, width + 16.0f, ROW_HEIGHT });
            y += ROW_HEIGHT;
        }
        y += Theme::SPACE_M;
    }

    tagsResultTitleY = y;
    if (!resultTagChips.empty())
    {
        y += 22.0f;
        float chipX = x;
        for (std::size_t i = 0; i < resultTagChips.size(); i++)
        {
            Button& chip = resultTagChips[i];
            float chipWidth = Fonts::measureWidth(chip.getText(), Theme::FONT_CAPTION + 1) + 28.0f;
            if (chipX + chipWidth > x + width)
            {
                chipX = x;
                y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_S;
            }
            chip.setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
            chipX += chipWidth + Theme::SPACE_S;
        }
        y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_L;
    }

    postsTitleY = y;
    if (!postRows.empty())
    {
        y += 22.0f;
        for (std::size_t i = 0; i < postRows.size(); i++)
        {
            postRows[i].setBounds({ x - 8.0f, y, width + 16.0f, ROW_HEIGHT });
            y += ROW_HEIGHT;
        }
    }
    y += Theme::SPACE_L;

    scroll.setContentHeight(y - scroll.getContentTop());
}

void ExploreScreen::update(Rectangle area)
{
    // The search box stays fixed above the scrolling content.
    searchBox.setBounds({ area.x + Theme::SPACE_L, area.y + Theme::SPACE_M,
                          area.width - Theme::SPACE_L * 2.0f, 44.0f });
    searchBox.update();

    // Results update as you type: search again whenever the text changes.
    if (searchBox.getText() != lastQuery)
    {
        lastQuery = searchBox.getText();
        findMatches();
        scroll.scrollToTop();
    }
    // Q3: Enter remembers the search.
    if (searchBox.wasSubmitted() && !lastQuery.empty())
    {
        rememberCurrentSearch();
    }
    bool searching = !lastQuery.empty();

    Rectangle listArea = { area.x, area.y + SEARCH_AREA_HEIGHT, area.width, area.height - SEARCH_AREA_HEIGHT };
    scroll.setBounds(listArea);
    scroll.update();

    float y = scroll.getContentTop() + Theme::SPACE_XS;
    if (searching)
    {
        layoutResults(area, y);
    }
    else
    {
        layoutBrowse(area, y);
    }

    scroll.beginInput();
    if (searching)
    {
        for (std::size_t i = 0; i < personRows.size(); i++)
        {
            personRows[i].update();
        }
        for (std::size_t i = 0; i < resultTagChips.size(); i++)
        {
            resultTagChips[i].update();
        }
        for (std::size_t i = 0; i < postRows.size(); i++)
        {
            postRows[i].update();
        }
    }
    else
    {
        if (!recentRows.empty())
        {
            clearRecentButton.update();
        }
        for (std::size_t i = 0; i < recentRows.size(); i++)
        {
            recentRows[i].update();
            recentRemoveButtons[i].update();
        }
        for (std::size_t i = 0; i < suggestionRows.size(); i++)
        {
            suggestionRows[i].update();
            suggestionFollowButtons[i].update();
        }
        for (std::size_t i = 0; i < tagChips.size(); i++)
        {
            tagChips[i].update();
        }
        for (std::size_t i = 0; i < tiles.size(); i++)
        {
            tiles[i].update();
        }
    }
    scroll.endInput();

    // Clicks: people open their profile, tags open the tag page, tiles and
    // post rows open the post.
    if (searching)
    {
        for (std::size_t i = 0; i < personRows.size(); i++)
        {
            if (personRows[i].wasClicked())
            {
                rememberCurrentSearch();   // Q3: a result was opened
                openProfile(matchingPeople[i]);
            }
        }
        for (std::size_t i = 0; i < resultTagChips.size(); i++)
        {
            if (resultTagChips[i].wasClicked())
            {
                rememberCurrentSearch();
                manager.push(new TagScreen(manager, "#" + matchingTags[i]));
            }
        }
        for (std::size_t i = 0; i < postRows.size(); i++)
        {
            if (postRows[i].wasClicked())
            {
                rememberCurrentSearch();
                openPost(matchingPosts[i].getPostId());
            }
        }
    }
    else
    {
        // Q3: search again, remove one, or clear all. The rows are rebuilt
        // after a change, so the loop stops there ("break").
        if (!recentRows.empty() && clearRecentButton.wasClicked())
        {
            services().search.clearRecentSearches(services().me());
            rebuildRecentRows();
        }
        for (std::size_t i = 0; i < recentRows.size(); i++)
        {
            if (recentRemoveButtons[i].wasClicked())
            {
                services().search.removeRecentSearch(services().me(), static_cast<int>(i));
                rebuildRecentRows();
                break;
            }
            if (recentRows[i].wasClicked())
            {
                std::string query = recentSearches[i];
                searchBox.setText(query);   // the results appear on the next frame
                services().search.rememberSearch(services().me(), query);   // moves it to the top
                rebuildRecentRows();
                break;
            }
        }
        for (std::size_t i = 0; i < suggestionRows.size(); i++)
        {
            if (suggestionFollowButtons[i].wasClicked())
            {
                followSuggestion(static_cast<int>(i));
            }
            else if (suggestionRows[i].wasClicked())
            {
                openProfile(suggestedIds[i]);
            }
        }
        for (std::size_t i = 0; i < tagChips.size(); i++)
        {
            if (tagChips[i].wasClicked())
            {
                manager.push(new TagScreen(manager, "#" + popularTags[i]));
            }
        }
        for (std::size_t i = 0; i < tiles.size(); i++)
        {
            if (tiles[i].wasClicked())
            {
                openPost(gridCards[i].getPostId());
            }
        }
    }
}

void ExploreScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    AppServices& app = services();

    scroll.beginDraw();
    if (lastQuery.empty())
    {
        // Q3: recent searches
        if (!recentRows.empty())
        {
            drawSectionTitle("RECENT SEARCHES", x, recentTitleY);
            clearRecentButton.draw();
            for (std::size_t i = 0; i < recentRows.size(); i++)
            {
                const Button& row = recentRows[i];
                row.draw();   // hover background
                Rectangle rowArea = row.getBounds();
                Icons::draw(Icons::SEARCH, { rowArea.x + 18.0f, rowArea.y + rowArea.height / 2.0f }, 14.0f,
                            Widget::toRaylib(theme.getTextFaint()));
                Fonts::drawText(Fonts::fitText(recentSearches[i], rowArea.width - 44.0f, Theme::FONT_BODY),
                                rowArea.x + 36.0f, rowArea.y + (rowArea.height - Theme::FONT_BODY) / 2.0f,
                                Theme::FONT_BODY, textMain);
                recentRemoveButtons[i].draw();
            }
        }
        // Q4: suggested people
        if (!suggestionRows.empty())
        {
            drawSectionTitle("SUGGESTED FOR YOU", x, suggestTitleY);
            for (std::size_t i = 0; i < suggestionRows.size(); i++)
            {
                Account* person = app.users.findAccount(suggestedIds[i]);
                if (person == nullptr)
                {
                    continue;
                }
                const Button& row = suggestionRows[i];
                row.draw();
                Rectangle rowArea = row.getBounds();
                Avatar avatar(person->getDisplayName());
                avatar.setImage(person->getAvatarName());
                avatar.setBounds({ rowArea.x + 8.0f, rowArea.y + 10.0f, 40.0f, 40.0f });
                avatar.draw();
                Fonts::drawText(Fonts::fitText(person->getDisplayName(), rowArea.width - 68.0f, Theme::FONT_BODY, true),
                                rowArea.x + 60.0f, rowArea.y + 12.0f, Theme::FONT_BODY, textMain, true);
                std::string reason = "Followed by " + std::to_string(suggestedCounts[i]) + " you follow";
                Fonts::drawText(Fonts::fitText("@" + person->getUsername() + "  -  " + reason, rowArea.width - 68.0f,
                                               Theme::FONT_META),
                                rowArea.x + 60.0f, rowArea.y + 33.0f, Theme::FONT_META, textMuted);
                suggestionFollowButtons[i].draw();
            }
        }
        drawSectionTitle("POPULAR TAGS", x, tagsTitleY);
        for (std::size_t i = 0; i < tagChips.size(); i++)
        {
            tagChips[i].draw();
        }
        drawSectionTitle("PUBLIC POSTS", x, gridTitleY);
        for (std::size_t i = 0; i < tiles.size(); i++)
        {
            Rectangle tile = tiles[i].getBounds();
            if (tile.y + tile.height >= area.y && tile.y <= area.y + area.height)
            {
                PostCard::drawTile(tile, gridCards[i], tiles[i].isHovered());
            }
        }
    }
    else
    {
        if (!personRows.empty())
        {
            drawSectionTitle("PEOPLE", x, peopleTitleY);
            for (std::size_t i = 0; i < personRows.size(); i++)
            {
                Account* person = app.users.findAccount(matchingPeople[i]);
                if (person == nullptr)
                {
                    continue;
                }
                const Button& row = personRows[i];
                row.draw();   // hover background
                Rectangle rowArea = row.getBounds();

                Avatar avatar(person->getDisplayName());
                avatar.setImage(person->getAvatarName());
                avatar.setBounds({ rowArea.x + 8.0f, rowArea.y + 10.0f, 40.0f, 40.0f });
                avatar.draw();
                Fonts::drawText(person->getDisplayName(), rowArea.x + 60.0f, rowArea.y + 12.0f,
                                Theme::FONT_BODY, textMain, true);
                Fonts::drawText(Fonts::fitText("@" + person->getUsername() + "  -  " + person->getDetailLine(),
                                               rowArea.width - 68.0f, Theme::FONT_META),
                                rowArea.x + 60.0f, rowArea.y + 33.0f, Theme::FONT_META, textMuted);
            }
        }
        if (!resultTagChips.empty())
        {
            drawSectionTitle("TAGS", x, tagsResultTitleY);
            for (std::size_t i = 0; i < resultTagChips.size(); i++)
            {
                resultTagChips[i].draw();
            }
        }
        if (!postRows.empty())
        {
            drawSectionTitle("POSTS", x, postsTitleY);
            for (std::size_t i = 0; i < postRows.size(); i++)
            {
                const Button& row = postRows[i];
                row.draw();
                Rectangle rowArea = row.getBounds();
                Post* post = app.posts.findPost(matchingPosts[i].getPostId());
                if (post == nullptr)
                {
                    continue;
                }
                // A small square for the post (its picture, or an icon for its
                // kind), then the author and a short piece of the text.
                Rectangle thumb = { rowArea.x + 8.0f, rowArea.y + (rowArea.height - RESULT_THUMB_SIZE) / 2.0f,
                                    RESULT_THUMB_SIZE, RESULT_THUMB_SIZE };
                PostCard::drawThumb(thumb, matchingPosts[i]);
                float textX = thumb.x + RESULT_THUMB_SIZE + Theme::SPACE_M;
                float textWidth = rowArea.x + rowArea.width - 8.0f - textX;
                Fonts::drawText(app.users.getDisplayName(post->getAuthorId()), textX, rowArea.y + 11.0f,
                                Theme::FONT_BODY, textMain, true);
                Fonts::drawText(Fonts::fitText(post->getShortText(), textWidth, Theme::FONT_META),
                                textX, rowArea.y + 33.0f, Theme::FONT_META, textMuted);
            }
        }
    }
    scroll.endDraw();
    scroll.draw();

    // The search box is drawn last so it stays above the list, with a hairline
    // under the search area.
    DrawRectangleRec({ area.x, area.y, area.width, SEARCH_AREA_HEIGHT - 1.0f }, Widget::toRaylib(theme.getBackground()));
    UiDraw::hairline(area.x, area.y + SEARCH_AREA_HEIGHT - 1.0f, area.width);
    searchBox.draw();
    if (searchBox.getText().empty() && !searchBox.isFocused())
    {
        Rectangle box = searchBox.getBounds();
        Icons::draw(Icons::SEARCH, { box.x + box.width - 22.0f, box.y + box.height / 2.0f }, 18.0f, textMuted);
    }

    if (!lastQuery.empty() && personRows.empty() && resultTagChips.empty() && postRows.empty())
    {
        drawEmptyState({ area.x, area.y + SEARCH_AREA_HEIGHT, area.width, area.height - SEARCH_AREA_HEIGHT },
                       Icons::SEARCH, "No results", "Nothing matches \"" + lastQuery + "\".");
    }
    if (lastQuery.empty() && tiles.empty())
    {
        drawEmptyState({ area.x, area.y + SEARCH_AREA_HEIGHT + 80.0f, area.width, area.height - SEARCH_AREA_HEIGHT - 80.0f },
                       Icons::SEARCH, "No public posts yet", "Public posts from everyone appear here.");
    }
}
