#pragma once

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// HighlightEditorScreen - manage one of YOUR highlights (feature R5):
// rename it, choose its cover from its own stories, remove stories, view it,
// or delete it. Every change goes through the StoryManager, which checks
// that you own the highlight; removing the last story deletes it.
class HighlightEditorScreen : public Screen
{
public:
    HighlightEditorScreen(ScreenManager& screenManager, int highlightId);

    std::string getTitle() const override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    int highlightId;
    bool titleLoaded;
    int selectedItem;           // index into the highlight's items, -1 = none
    TextBox titleBox;
    Button renameButton;
    Button viewButton;
    Button coverButton;
    Button removeButton;
    Button deleteButton;
    ScrollView scroll;
    DynamicArray<Button> itemButtons;
    float gridTop;
};
