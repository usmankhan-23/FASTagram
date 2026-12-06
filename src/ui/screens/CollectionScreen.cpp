#include "ui/screens/CollectionScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/Widget.h"

static const float TILE_GAP = 2.0f;
static const float REMOVE_HEIGHT = 30.0f;

CollectionScreen::CollectionScreen(ScreenManager& screenManager, int shownCollectionId)
    : Screen(screenManager),
      collectionId(shownCollectionId),
      collectionGone(false),
      unavailable(0),
      hintY(0.0f),
      renaming(false),
      renameBox("Collection name"),
      renameSave("Save", Button::PRIMARY),
      renameCancel("Cancel", Button::SECONDARY)
{
    renameBox.setMaxLength(Collection::MAX_NAME_LENGTH);
    refresh();
}

bool CollectionScreen::isRealCollection() const
{
    return collectionId != SavedManager::ALL_SAVED;
}

std::string CollectionScreen::getTitle() const
{
    if (!isRealCollection())
    {
        return "All saved";
    }
    Collection* collection = services().saved.findOwnCollection(collectionId, services().me());
    return collection == nullptr ? std::string("Collection") : collection->getName();
}

void CollectionScreen::addTopBarActions(TopBar& bar) const
{
    if (isRealCollection())
    {
        bar.setTextAction(0, "Rename");
        bar.setTextAction(1, "Delete");
    }
}

void CollectionScreen::onTopBarAction(int slot)
{
    if (!isRealCollection())
    {
        return;
    }
    if (slot == 0)
    {
        renaming = true;
        renameBox.setText(getTitle());
        renameBox.setError("");
        renameBox.setFocused(true);
    }
    else if (slot == 1)
    {
        manager.askToConfirm(this, DELETE_REQUEST, "Delete collection?",
                             "The posts stay in All saved. Only this collection is removed.", "Delete", true);
    }
}

void CollectionScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId == DELETE_REQUEST && confirmed)
    {
        services().saved.deleteCollection(collectionId, services().me());
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        manager.showToast("Collection deleted");
        collectionGone = true;
    }
}

void CollectionScreen::onShow()
{
    refresh();
}

void CollectionScreen::refresh()
{
    AppServices& app = services();
    cards.clear();
    tiles.clear();
    removeButtons.clear();
    if (isRealCollection() && app.saved.findOwnCollection(collectionId, app.me()) == nullptr)
    {
        collectionGone = true;   // deleted (or never ours): nothing to show
        return;
    }
    DynamicArray<Post*> list = app.saved.getSavedPosts(app.me(), collectionId);
    for (std::size_t i = 0; i < list.size(); i++)
    {
        PostCard card;
        fillCard(card, *list[i]);
        cards.push_back(card);
        tiles.push_back(Button("", Button::TEXT));
        removeButtons.push_back(Button(isRealCollection() ? "Remove" : "Unsave", Button::TEXT));
    }
    unavailable = app.saved.countUnavailable(app.me(), collectionId);
}

void CollectionScreen::update(Rectangle area)
{
    if (collectionGone)
    {
        manager.goBack();
        return;
    }
    scroll.setBounds(area);
    scroll.update();

    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    if (renaming)
    {
        renameBox.setBounds({ x, y, width, 44.0f });
        y += 44.0f + 24.0f;
        float half = (width - Theme::SPACE_S) / 2.0f;
        renameCancel.setBounds({ x, y, half, 38.0f });
        renameSave.setBounds({ x + half + Theme::SPACE_S, y, half, 38.0f });
        y += 38.0f + Theme::SPACE_M;
    }
    hintY = y;
    y += 26.0f;
    float tileSize = (area.width - TILE_GAP * 2.0f) / 3.0f;
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        int column = static_cast<int>(i % 3);
        int row = static_cast<int>(i / 3);
        float tileY = y + row * (tileSize + REMOVE_HEIGHT + TILE_GAP);
        float tileX = area.x + column * (tileSize + TILE_GAP);
        tiles[i].setBounds({ tileX, tileY, tileSize, tileSize });
        removeButtons[i].setBounds({ tileX, tileY + tileSize, tileSize, REMOVE_HEIGHT });
    }
    int rows = static_cast<int>((tiles.size() + 2) / 3);
    y += rows * (tileSize + REMOVE_HEIGHT + TILE_GAP) + Theme::SPACE_L;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    if (renaming)
    {
        renameBox.update();
        renameSave.update();
        renameCancel.update();
    }
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        tiles[i].update();
        removeButtons[i].update();
    }
    scroll.endInput();

    if (renaming && renameCancel.wasClicked())
    {
        renaming = false;
        return;
    }
    if (renaming && (renameSave.wasClicked() || renameBox.wasSubmitted()))
    {
        services().saved.renameCollection(collectionId, services().me(), renameBox.getText());
        if (ErrorState::hasError())
        {
            renameBox.setError(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        renaming = false;
        manager.showToast("Collection renamed");
        return;
    }
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        if (removeButtons[i].wasClicked())
        {
            AppServices& app = services();
            if (isRealCollection())
            {
                app.saved.removeFromCollection(app.me(), cards[i].getPostId(), collectionId);
                manager.showToast("Removed from this collection");
            }
            else
            {
                app.saved.unsave(app.me(), cards[i].getPostId());
                manager.showToast("Removed from saved");
            }
            refresh();
            return;
        }
        if (tiles[i].wasClicked())
        {
            openPost(cards[i].getPostId());
            return;
        }
    }
}

void CollectionScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    scroll.beginDraw();
    if (renaming)
    {
        renameBox.draw();
        renameSave.draw();
        renameCancel.draw();
    }
    std::string hint = std::to_string(cards.size()) + (cards.size() == 1 ? " post" : " posts");
    if (unavailable > 0)
    {
        hint += "  -  " + std::to_string(unavailable) + " no longer available";
    }
    Fonts::drawText(hint, area.x + Theme::SPACE_L, hintY, Theme::FONT_CAPTION + 1,
                    Widget::toRaylib(theme.getTextMuted()));
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        PostCard::drawTile(tiles[i].getBounds(), cards[i], tiles[i].isHovered());
        removeButtons[i].draw();
    }
    scroll.endDraw();
    scroll.draw();

    if (tiles.empty())
    {
        drawEmptyState({ area.x, area.y + 60.0f, area.width, area.height - 60.0f }, Icons::BOOKMARK,
                       "Nothing saved here",
                       isRealCollection() ? "Save a post with the bookmark, then choose \"Add to collection\"."
                                          : "Tap the bookmark under any post to save it.");
    }
}
