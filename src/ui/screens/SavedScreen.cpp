#include "ui/screens/SavedScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "ui/screens/CollectionScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float TILE_GAP = 12.0f;
static const float NAME_HEIGHT = 44.0f;   // name and count under each tile

SavedScreen::SavedScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      nameBox("New collection name"),
      createButton("Create", Button::PRIMARY),
      tilesTop(0.0f)
{
    nameBox.setMaxLength(Collection::MAX_NAME_LENGTH);
    refresh();
}

std::string SavedScreen::getTitle() const
{
    return "Saved";
}

void SavedScreen::onShow()
{
    refresh();   // a collection may have been renamed, deleted or filled
}

void SavedScreen::refresh()
{
    AppServices& app = services();
    collectionIds.clear();
    names.clear();
    counts.clear();
    hasCover.clear();
    covers.clear();
    tiles.clear();

    DynamicArray<Collection*> own = app.saved.getCollectionsOf(app.me());
    // Entry 0 is "All saved"; then every collection, oldest first.
    for (int i = -1; i < static_cast<int>(own.size()); i++)
    {
        int id = i == -1 ? SavedManager::ALL_SAVED : own[static_cast<std::size_t>(i)]->getId();
        collectionIds.push_back(id);
        names.push_back(i == -1 ? std::string("All saved") : own[static_cast<std::size_t>(i)]->getName());
        counts.push_back(static_cast<int>(app.saved.getSavedPosts(app.me(), id).size()));
        Post* cover = app.saved.getCoverPost(app.me(), id);
        PostCard card;
        if (cover != nullptr)
        {
            fillCard(card, *cover);
        }
        hasCover.push_back(cover != nullptr);
        covers.push_back(card);
        tiles.push_back(Button("", Button::TEXT));
    }
}

void SavedScreen::createCollection()
{
    AppServices& app = services();
    Collection* made = app.saved.createCollection(app.me(), nameBox.getText());
    if (ErrorState::hasError() || made == nullptr)
    {
        nameBox.setError(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    nameBox.setText("");
    nameBox.setError("");
    manager.showToast("Collection \"" + made->getName() + "\" created");
    refresh();
}

void SavedScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();

    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    float buttonWidth = 90.0f;
    nameBox.setBounds({ x, y, width - buttonWidth - Theme::SPACE_S, 44.0f });
    createButton.setBounds({ x + width - buttonWidth, y, buttonWidth, 44.0f });
    y += 44.0f + 26.0f + Theme::SPACE_M;   // room for an error line
    tilesTop = y;

    float tileSize = (width - TILE_GAP) / 2.0f;
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        int column = static_cast<int>(i % 2);
        int row = static_cast<int>(i / 2);
        tiles[i].setBounds({ x + column * (tileSize + TILE_GAP), y + row * (tileSize + NAME_HEIGHT + TILE_GAP),
                             tileSize, tileSize + NAME_HEIGHT });
    }
    int rows = static_cast<int>((tiles.size() + 1) / 2);
    y += rows * (tileSize + NAME_HEIGHT + TILE_GAP) + Theme::SPACE_L;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    nameBox.update();
    createButton.update();
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        tiles[i].update();
    }
    scroll.endInput();

    if (createButton.wasClicked() || nameBox.wasSubmitted())
    {
        createCollection();
        return;
    }
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        if (tiles[i].wasClicked())
        {
            manager.push(new CollectionScreen(manager, collectionIds[i]));
            return;
        }
    }
}

void SavedScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    scroll.beginDraw();
    nameBox.draw();
    createButton.draw();
    Fonts::drawText("Only you can see what you saved.", area.x + Theme::SPACE_L, tilesTop - 22.0f,
                    Theme::FONT_CAPTION + 1, Widget::toRaylib(theme.getTextMuted()));

    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        Rectangle tile = tiles[i].getBounds();
        Rectangle picture = { tile.x, tile.y, tile.width, tile.width };
        if (hasCover[i])
        {
            PostCard::drawTile(picture, covers[i], tiles[i].isHovered());
        }
        else
        {
            UiDraw::card(picture, static_cast<float>(Theme::RADIUS_CARD));
            Icons::draw(Icons::BOOKMARK, { picture.x + picture.width / 2.0f, picture.y + picture.height / 2.0f },
                        30.0f, Widget::toRaylib(theme.getTextFaint()));
        }
        Fonts::drawText(names[i], tile.x + 2.0f, picture.y + picture.height + 6.0f, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMain()), true);
        std::string count = std::to_string(counts[i]) + (counts[i] == 1 ? " post" : " posts");
        Fonts::drawText(count, tile.x + 2.0f, picture.y + picture.height + 25.0f, Theme::FONT_CAPTION + 1,
                        Widget::toRaylib(theme.getTextMuted()));
    }
    scroll.endDraw();
    scroll.draw();
}
