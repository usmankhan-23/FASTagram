#include "ui/screens/ArchivedPostsScreen.h"

#include "core/Theme.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/Widget.h"

static const float TILE_GAP = 2.0f;

ArchivedPostsScreen::ArchivedPostsScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      hintY(0.0f)
{
    refresh();
}

std::string ArchivedPostsScreen::getTitle() const
{
    return "Archived posts";
}

// Coming back from a post that was restored: the list is shorter now.
void ArchivedPostsScreen::onShow()
{
    refresh();
}

void ArchivedPostsScreen::refresh()
{
    AppServices& app = services();
    cards.clear();
    tiles.clear();
    // The owner's own archive (the PostManager gives nothing to anyone else).
    DynamicArray<Post*> list = app.posts.getArchivedPosts(app.me(), app.me());
    for (std::size_t i = 0; i < list.size(); i++)
    {
        PostCard card;
        fillCard(card, *list[i]);
        cards.push_back(card);
        tiles.push_back(Button("", Button::TEXT));
    }
}

void ArchivedPostsScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();

    float y = scroll.getContentTop() + Theme::SPACE_M;
    hintY = y;
    y += 40.0f;
    float tileSize = (area.width - TILE_GAP * 2.0f) / 3.0f;
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        int column = static_cast<int>(i % 3);
        int row = static_cast<int>(i / 3);
        tiles[i].setBounds({ area.x + column * (tileSize + TILE_GAP), y + row * (tileSize + TILE_GAP), tileSize,
                             tileSize });
    }
    int rows = static_cast<int>((tiles.size() + 2) / 3);
    y += rows * (tileSize + TILE_GAP) + Theme::SPACE_L;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        tiles[i].update();
    }
    scroll.endInput();

    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        if (tiles[i].wasClicked())
        {
            openPost(cards[i].getPostId());
            return;
        }
    }
}

void ArchivedPostsScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    scroll.beginDraw();
    DynamicArray<std::string> lines =
        Fonts::wrapText("Only you can see these. Open one and use \"...\" to restore it.",
                        area.width - Theme::SPACE_L * 2.0f, Theme::FONT_CAPTION + 1);
    for (std::size_t i = 0; i < lines.size() && i < 2; i++)
    {
        Fonts::drawText(lines[i], area.x + Theme::SPACE_L, hintY + i * 17.0f, Theme::FONT_CAPTION + 1,
                        Widget::toRaylib(theme.getTextMuted()));
    }
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        PostCard::drawTile(tiles[i].getBounds(), cards[i], tiles[i].isHovered());
    }
    scroll.endDraw();
    scroll.draw();

    if (tiles.empty())
    {
        drawEmptyState({ area.x, area.y + 60.0f, area.width, area.height - 60.0f }, Icons::BOOKMARK,
                       "No archived posts", "Archive a post from its \"...\" menu.");
    }
}
