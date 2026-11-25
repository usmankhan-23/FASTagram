#include "ui/screens/ExploreScreen.h"

#include "core/Theme.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/TagScreen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/Widget.h"

static const float SEARCH_AREA_HEIGHT = 68.0f;
static const float ROW_HEIGHT = 60.0f;
static const float TILE_GAP = 2.0f;
static const int POPULAR_TAG_COUNT = 8;

ExploreScreen::ExploreScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      searchBox("Search people, posts and #tags"),
      lastQuery(""),
      tagsTitleY(0.0f), gridTitleY(0.0f),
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

    // Popular tags: the tags with the most posts (simple selection: pick the
    // biggest remaining one, eight times).
    std::vector<std::string> allTags = app.search.findTags("");
    popularTags.clear();
    while (static_cast<int>(popularTags.size()) < POPULAR_TAG_COUNT && !allTags.empty())
    {
        std::size_t best = 0;
        for (std::size_t i = 1; i < allTags.size(); i++)
        {
            if (app.posts.countPostsWithTag(allTags[i]) > app.posts.countPostsWithTag(allTags[best]))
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
    std::vector<Post*> posts = app.posts.getExplorePosts(app.me());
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

    std::vector<Account*> people = app.search.findPeople(query, app.me());
    for (std::size_t i = 0; i < people.size(); i++)
    {
        matchingPeople.push_back(people[i]->getId());
        personRows.push_back(Button("", Button::TEXT));
    }

    matchingTags = app.search.findTags(query);
    for (std::size_t i = 0; i < matchingTags.size(); i++)
    {
        resultTagChips.push_back(Button("#" + matchingTags[i], Button::CHIP));
    }

    std::vector<Post*> posts = app.search.findPosts(query, app.me());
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
                openProfile(matchingPeople[i]);
            }
        }
        for (std::size_t i = 0; i < resultTagChips.size(); i++)
        {
            if (resultTagChips[i].wasClicked())
            {
                manager.push(new TagScreen(manager, "#" + matchingTags[i]));
            }
        }
        for (std::size_t i = 0; i < postRows.size(); i++)
        {
            if (postRows[i].wasClicked())
            {
                openPost(matchingPosts[i].getPostId());
            }
        }
    }
    else
    {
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
                Fonts::drawText("@" + person->getUsername() + "  -  " + person->getDetailLine(),
                                rowArea.x + 60.0f, rowArea.y + 33.0f, Theme::FONT_CAPTION, textMuted);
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
                Fonts::drawText(app.users.getDisplayName(post->getAuthorId()), rowArea.x + 8.0f, rowArea.y + 10.0f,
                                Theme::FONT_BODY, textMain, true);
                Fonts::drawText(Fonts::fitText(post->getShortText(), rowArea.width - 16.0f, Theme::FONT_CAPTION + 1),
                                rowArea.x + 8.0f, rowArea.y + 32.0f, Theme::FONT_CAPTION + 1, textMuted);
            }
        }
    }
    scroll.endDraw();
    scroll.draw();

    // The search box is drawn last so it stays above the list.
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
