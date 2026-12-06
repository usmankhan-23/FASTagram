#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// SavedScreen (P8) - opened from your own profile. Shows "All saved" and
// every collection as a tile with the newest saved post as its cover, and
// lets you make a new collection. A tile opens a CollectionScreen.
// Saved posts are private: the SavedManager only answers about the
// signed-in account's own items.
class SavedScreen : public Screen
{
public:
    explicit SavedScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();
    void createCollection();

    ScrollView scroll;
    TextBox nameBox;
    Button createButton;

    // One tile per entry: Id SavedManager::ALL_SAVED first, then each collection.
    DynamicArray<int> collectionIds;
    DynamicArray<std::string> names;
    DynamicArray<int> counts;
    DynamicArray<bool> hasCover;
    DynamicArray<PostCard> covers;   // the cover post of each tile (if any)
    DynamicArray<Button> tiles;
    float tilesTop;
};
