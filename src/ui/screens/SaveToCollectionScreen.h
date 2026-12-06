#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// SaveToCollectionScreen (P8): chooses the collections a saved post is in.
// Opened from the "Add to collection" toast after saving a post (and from
// a post's own detail screen). Each row switches one collection on or
// off; a new collection can be made here and the post goes straight in.
class SaveToCollectionScreen : public Screen
{
public:
    SaveToCollectionScreen(ScreenManager& screenManager, int postId);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();

    int postId;
    ScrollView scroll;
    TextBox nameBox;
    Button createButton;
    Button unsaveButton;
    DynamicArray<int> collectionIds;
    DynamicArray<std::string> names;
    DynamicArray<Button> rows;
    float listTitleY;
};
