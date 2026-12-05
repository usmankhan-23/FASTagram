#include "ui/screens/TagScreen.h"

#include "core/TextParser.h"
#include "core/Theme.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

TagScreen::TagScreen(ScreenManager& screenManager, const std::string& hashtag)
    : Screen(screenManager),
      tag(TextParser::toLowercase(hashtag)),
      headerY(0.0f)
{
    if (tag.empty() || tag[0] != '#')
    {
        tag = "#" + tag;
    }
    refresh();
}

std::string TagScreen::getTitle() const
{
    return tag;
}

void TagScreen::onShow()
{
    refresh();
}

void TagScreen::refresh()
{
    AppServices& app = services();
    DynamicArray<Post*> posts = app.posts.getPostsWithTag(tag, app.me());

    // Keep the old cards for a moment so the new ones can continue their
    // animations (the heart pop after a like). Only when the list is rebuilt.
    DynamicArray<PostCard> oldCards = cards;
    cards.clear();
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        PostCard card;
        fillCard(card, *posts[i]);
        cards.push_back(card);
    }
    keepCardMotion(cards, oldCards);
}

void TagScreen::layoutAll(Rectangle area)
{
    float y = scroll.getContentTop() + Theme::SPACE_L;
    headerY = y;
    y += Theme::FONT_HEADING + 8.0f + Theme::FONT_BODY + Theme::SPACE_L;
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        y += cards[i].layoutCard(area.x, y, area.width);   // hairlines separate the posts (as on Home)
    }
    scroll.setContentHeight(y - scroll.getContentTop());
}

void TagScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    layoutAll(area);

    scroll.beginInput();
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        cards[i].update();
    }
    scroll.endInput();

    bool changed = false;
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        // A link to this same tag page would only open it again, so it is ignored.
        if (handleCard(cards[i], tag))
        {
            changed = true;
        }
    }
    if (changed)
    {
        refresh();
        layoutAll(area);
    }
}

void TagScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    scroll.beginDraw();

    // The tag as the page heading (Inter Bold), the number of posts under it.
    Fonts::drawTitle(tag, area.x + Theme::SPACE_L, headerY, Theme::FONT_HEADING,
                     Widget::toRaylib(theme.getTextMain()));
    std::string count = std::to_string(cards.size()) + " posts";
    if (cards.size() == 1)
    {
        count = "1 post";
    }
    Fonts::drawText(count, area.x + Theme::SPACE_L, headerY + Theme::FONT_HEADING + 8.0f,
                    Theme::FONT_BODY, Widget::toRaylib(theme.getTextMuted()));
    UiDraw::hairline(area.x, headerY + Theme::FONT_HEADING + 8.0f + Theme::FONT_BODY + Theme::SPACE_L - 1.0f, area.width);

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
