#include "ui/screens/ExploreScreen.h"

#include <cctype>

#include "core/Theme.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/TagScreen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/Widget.h"

static const float SEARCH_AREA_HEIGHT = 68.0f;
static const float ROW_HEIGHT = 60.0f;
static const float TILE_GAP = 2.0f;

// True if "text" contains "part", ignoring capital letters.
static bool containsIgnoringCase(const std::string& text, const std::string& part)
{
    std::string lowerText = text;
    std::string lowerPart = part;
    for (std::size_t i = 0; i < lowerText.size(); i++)
    {
        lowerText[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(lowerText[i])));
    }
    for (std::size_t i = 0; i < lowerPart.size(); i++)
    {
        lowerPart[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(lowerPart[i])));
    }
    return lowerText.find(lowerPart) != std::string::npos;
}

ExploreScreen::ExploreScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      searchBox("Search people, posts and #tags"),
      lastQuery(""),
      tagsTitleY(0.0f), gridTitleY(0.0f),
      peopleTitleY(0.0f), tagsResultTitleY(0.0f), postsTitleY(0.0f)
{
    searchBox.setMaxLength(40);

    for (int i = 0; i < SampleContent::TAG_COUNT; i++)
    {
        tagChips[i] = Button(SampleContent::getTag(i), Button::CHIP);
    }
    for (int i = 0; i < SampleContent::POST_COUNT; i++)
    {
        PostCard card;
        SampleContent::loadPost(i, card);
        posts.push_back(card);
        tiles.push_back(Button("", Button::TEXT));
        postRows.push_back(Button("", Button::TEXT));
    }
    for (int i = 0; i < SampleContent::PERSON_COUNT; i++)
    {
        personRows.push_back(Button("", Button::TEXT));
    }
}

std::string ExploreScreen::getTitle() const
{
    return "Explore";
}

// Feature Q1/Q2: works out which people, tags and posts match the search.
void ExploreScreen::findMatches()
{
    std::string query = searchBox.getText();
    matchingPeople.clear();
    matchingTags.clear();
    matchingPosts.clear();

    // A leading '#' is ignored, so "#pro" and "pro" find the same tags.
    std::string tagQuery = query;
    if (!tagQuery.empty() && tagQuery[0] == '#')
    {
        tagQuery = tagQuery.substr(1);
    }

    for (int i = 0; i < SampleContent::PERSON_COUNT; i++)
    {
        if (containsIgnoringCase(SampleContent::getPersonName(i), query) ||
            containsIgnoringCase(SampleContent::getPersonUsername(i), query))
        {
            matchingPeople.push_back(i);
        }
    }
    for (int i = 0; i < SampleContent::TAG_COUNT; i++)
    {
        if (!tagQuery.empty() && containsIgnoringCase(SampleContent::getTag(i), tagQuery))
        {
            matchingTags.push_back(i);
        }
    }
    for (int i = 0; i < SampleContent::POST_COUNT; i++)
    {
        std::string searchable = posts[i].getCaption() + " " + posts[i].getTitle();
        if (containsIgnoringCase(searchable, query))
        {
            matchingPosts.push_back(i);
        }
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
    for (int i = 0; i < SampleContent::TAG_COUNT; i++)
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
    if (!matchingPeople.empty())
    {
        y += 22.0f;
        for (std::size_t i = 0; i < matchingPeople.size(); i++)
        {
            personRows[matchingPeople[i]].setBounds({ x - 8.0f, y, width + 16.0f, ROW_HEIGHT });
            y += ROW_HEIGHT;
        }
        y += Theme::SPACE_M;
    }

    tagsResultTitleY = y;
    if (!matchingTags.empty())
    {
        y += 22.0f;
        float chipX = x;
        for (std::size_t i = 0; i < matchingTags.size(); i++)
        {
            Button& chip = tagChips[matchingTags[i]];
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
    if (!matchingPosts.empty())
    {
        y += 22.0f;
        for (std::size_t i = 0; i < matchingPosts.size(); i++)
        {
            postRows[matchingPosts[i]].setBounds({ x - 8.0f, y, width + 16.0f, ROW_HEIGHT });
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
        for (std::size_t i = 0; i < matchingPeople.size(); i++)
        {
            personRows[matchingPeople[i]].update();
        }
        for (std::size_t i = 0; i < matchingTags.size(); i++)
        {
            tagChips[matchingTags[i]].update();
        }
        for (std::size_t i = 0; i < matchingPosts.size(); i++)
        {
            postRows[matchingPosts[i]].update();
        }
    }
    else
    {
        for (int i = 0; i < SampleContent::TAG_COUNT; i++)
        {
            tagChips[i].update();
        }
        for (std::size_t i = 0; i < tiles.size(); i++)
        {
            tiles[i].update();
        }
    }
    scroll.endInput();

    // Clicks: tags open the tag page, tiles and post rows open the post.
    for (int i = 0; i < SampleContent::TAG_COUNT; i++)
    {
        if (tagChips[i].wasClicked())
        {
            manager.push(new TagScreen(manager, SampleContent::getTag(i)));
        }
    }
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        if ((!searching && tiles[i].wasClicked()) || (searching && postRows[i].wasClicked()))
        {
            manager.push(new PostDetailScreen(manager, static_cast<int>(i)));
        }
    }
}

// One square tile of the grid. Each kind of post gets a simple preview.
void ExploreScreen::drawTile(int index) const
{
    const Theme& theme = Theme::current();
    const PostCard& post = posts[index];
    Rectangle tile = tiles[index].getBounds();
    float padding = 10.0f;

    if (post.getKind() == PostCard::PHOTO || post.getKind() == PostCard::CAROUSEL)
    {
        PostCard::drawPicture(tile, post.getPictureSeed(), PostCard::FILTER_NONE, 0.0f);
        if (post.getKind() == PostCard::CAROUSEL)
        {
            // Two small squares in the corner mean "several pictures".
            Color mark = { 255, 255, 255, 230 };
            DrawRectangleLinesEx({ tile.x + tile.width - 24.0f, tile.y + 8.0f, 12.0f, 12.0f }, 2.0f, mark);
            DrawRectangleLinesEx({ tile.x + tile.width - 20.0f, tile.y + 12.0f, 12.0f, 12.0f }, 2.0f, mark);
        }
    }
    else
    {
        // Text-based posts: a soft square with a label and a few words.
        DrawRectangleRec(tile, Widget::toRaylib(theme.getPrimarySoft()));
        std::string label = "TEXT";
        std::string text = post.getCaption();
        if (post.getKind() == PostCard::POLL)
        {
            label = "POLL";
        }
        else if (post.getKind() == PostCard::NOTICE)
        {
            label = "NOTICE";
            text = post.getTitle();
        }
        else if (post.getKind() == PostCard::LOST_FOUND)
        {
            label = "LOST & FOUND";
            text = post.getTitle();
        }
        Fonts::drawText(label, tile.x + padding, tile.y + padding, 11, Widget::toRaylib(theme.getPrimary()), true);
        std::vector<std::string> lines = Fonts::wrapText(text, tile.width - padding * 2.0f, Theme::FONT_CAPTION + 1);
        for (std::size_t i = 0; i < lines.size() && i < 4; i++)
        {
            Fonts::drawText(lines[i], tile.x + padding, tile.y + padding + 20.0f + i * 18.0f,
                            Theme::FONT_CAPTION + 1, Widget::toRaylib(theme.getTextMain()));
        }
    }

    // A light layer while the mouse is over the tile.
    if (tiles[index].isHovered())
    {
        DrawRectangleRec(tile, Color{ 255, 255, 255, 60 });
    }
}

void ExploreScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;

    scroll.beginDraw();
    if (lastQuery.empty())
    {
        drawSectionTitle("POPULAR TAGS", x, tagsTitleY);
        for (int i = 0; i < SampleContent::TAG_COUNT; i++)
        {
            tagChips[i].draw();
        }
        drawSectionTitle("PUBLIC POSTS", x, gridTitleY);
        for (std::size_t i = 0; i < tiles.size(); i++)
        {
            drawTile(static_cast<int>(i));
        }
    }
    else
    {
        if (!matchingPeople.empty())
        {
            drawSectionTitle("PEOPLE", x, peopleTitleY);
            for (std::size_t i = 0; i < matchingPeople.size(); i++)
            {
                int person = matchingPeople[i];
                const Button& row = personRows[person];
                row.draw();   // hover background
                Rectangle rowArea = row.getBounds();

                Avatar avatar(SampleContent::getPersonName(person));
                avatar.setBounds({ rowArea.x + 8.0f, rowArea.y + 10.0f, 40.0f, 40.0f });
                avatar.draw();
                Fonts::drawText(SampleContent::getPersonName(person), rowArea.x + 60.0f, rowArea.y + 12.0f,
                                Theme::FONT_BODY, textMain, true);
                Fonts::drawText("@" + SampleContent::getPersonUsername(person) + "  -  " +
                                SampleContent::getPersonType(person),
                                rowArea.x + 60.0f, rowArea.y + 33.0f, Theme::FONT_CAPTION, textMuted);
            }
        }
        if (!matchingTags.empty())
        {
            drawSectionTitle("TAGS", x, tagsResultTitleY);
            for (std::size_t i = 0; i < matchingTags.size(); i++)
            {
                tagChips[matchingTags[i]].draw();
            }
        }
        if (!matchingPosts.empty())
        {
            drawSectionTitle("POSTS", x, postsTitleY);
            for (std::size_t i = 0; i < matchingPosts.size(); i++)
            {
                int index = matchingPosts[i];
                const Button& row = postRows[index];
                row.draw();
                Rectangle rowArea = row.getBounds();
                std::string text = posts[index].getCaption();
                if (posts[index].getKind() == PostCard::NOTICE || posts[index].getKind() == PostCard::LOST_FOUND)
                {
                    text = posts[index].getTitle();
                }
                Fonts::drawText(posts[index].getAuthorName(), rowArea.x + 8.0f, rowArea.y + 10.0f,
                                Theme::FONT_BODY, textMain, true);
                Fonts::drawText(Fonts::fitText(text, rowArea.width - 16.0f, Theme::FONT_CAPTION + 1),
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

    if (!lastQuery.empty() && matchingPeople.empty() && matchingTags.empty() && matchingPosts.empty())
    {
        drawEmptyState({ area.x, area.y + SEARCH_AREA_HEIGHT, area.width, area.height - SEARCH_AREA_HEIGHT },
                       Icons::SEARCH, "No results", "Nothing matches \"" + lastQuery + "\".");
    }
}
