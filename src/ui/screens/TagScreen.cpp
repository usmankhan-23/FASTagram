#include "ui/screens/TagScreen.h"

#include <cctype>

#include "core/Theme.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

// Returns a lower-case copy, so "#Procom" and "#procom" count as the same tag.
static std::string toLowerCase(const std::string& text)
{
    std::string result = text;
    for (std::size_t i = 0; i < result.size(); i++)
    {
        result[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(result[i])));
    }
    return result;
}

bool TagScreen::containsTag(const std::string& text, const std::string& hashtag)
{
    std::string lowerText = toLowerCase(text);
    std::string lowerTag = toLowerCase(hashtag);

    std::size_t position = lowerText.find(lowerTag);
    while (position != std::string::npos)
    {
        // It must be a whole word: "#lab" must not match "#labs".
        std::size_t after = position + lowerTag.size();
        bool endsWord = (after == lowerText.size()) ||
                        !(std::isalnum(static_cast<unsigned char>(lowerText[after])) || lowerText[after] == '_');
        if (endsWord)
        {
            return true;
        }
        position = lowerText.find(lowerTag, position + 1);
    }
    return false;
}

TagScreen::TagScreen(ScreenManager& screenManager, const std::string& hashtag)
    : Screen(screenManager),
      tag(hashtag),
      headerY(0.0f)
{
    for (int i = 0; i < SampleContent::POST_COUNT; i++)
    {
        PostCard card;
        SampleContent::loadPost(i, card);
        if (containsTag(card.getCaption(), tag))
        {
            cards.push_back(card);
            postIndexes.push_back(i);
        }
    }
}

std::string TagScreen::getTitle() const
{
    return tag;
}

void TagScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();

    float y = scroll.getContentTop() + Theme::SPACE_L;
    headerY = y;
    y += Theme::FONT_HEADING + 8.0f + Theme::FONT_BODY + Theme::SPACE_L;
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        y += cards[i].layoutCard(area.x, y, area.width) + 8.0f;
    }
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        cards[i].update();
    }
    scroll.endInput();

    for (std::size_t i = 0; i < cards.size(); i++)
    {
        if (cards[i].wasOpenRequested())
        {
            manager.push(new PostDetailScreen(manager, postIndexes[i]));
        }
        if (cards[i].wasAuthorClicked())
        {
            openAuthor(cards[i].getAuthorName());
        }
        // A link to this same tag page would only open it again, so it is ignored.
        std::string link = cards[i].getClickedLink();
        if (toLowerCase(link) != toLowerCase(tag))
        {
            openLink(link);
        }
    }
}

void TagScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    scroll.beginDraw();

    Fonts::drawText(tag, area.x + Theme::SPACE_L, headerY, Theme::FONT_HEADING,
                    Widget::toRaylib(theme.getPrimary()), true);
    std::string count = std::to_string(cards.size()) + " posts";
    if (cards.size() == 1)
    {
        count = "1 post";
    }
    Fonts::drawText(count, area.x + Theme::SPACE_L, headerY + Theme::FONT_HEADING + 8.0f,
                    Theme::FONT_BODY, Widget::toRaylib(theme.getTextMuted()));

    for (std::size_t i = 0; i < cards.size(); i++)
    {
        cards[i].draw();
    }

    scroll.endDraw();
    scroll.draw();

    if (cards.empty())
    {
        drawEmptyState(area, Icons::SEARCH, "No posts yet", "Nobody has used " + tag + " so far.");
    }
}
