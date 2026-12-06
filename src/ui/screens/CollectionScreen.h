#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// CollectionScreen (P8): the saved posts of one collection (or of
// "All saved"), as a grid of tiles. A real collection can be renamed or
// deleted here (top bar), and each post can be taken out of it.
// Saved posts that the viewer may no longer see (a private or blocked
// author) are counted as "unavailable" instead of being shown.
class CollectionScreen : public Screen
{
public:
    // collectionId = SavedManager::ALL_SAVED for every saved post.
    CollectionScreen(ScreenManager& screenManager, int collectionId);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onShow() override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int DELETE_REQUEST = 1;
    bool isRealCollection() const;
    void refresh();

    int collectionId;
    bool collectionGone;   // deleted: the screen closes itself
    ScrollView scroll;
    DynamicArray<PostCard> cards;
    DynamicArray<Button> tiles;
    DynamicArray<Button> removeButtons;   // take the post out (of the collection / of saved)
    int unavailable;
    float hintY;

    bool renaming;
    TextBox renameBox;
    Button renameSave;
    Button renameCancel;
};
