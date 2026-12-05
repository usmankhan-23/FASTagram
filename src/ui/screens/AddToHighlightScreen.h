#pragma once

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// AddToHighlightScreen - puts one of YOUR active stories into a highlight
// (feature R5): into an existing highlight, or into a new one with a title.
// The StoryManager copies a snapshot of the story (its picture name and
// time), so the highlight keeps it after the story expires.
class AddToHighlightScreen : public Screen
{
public:
    AddToHighlightScreen(ScreenManager& screenManager, int storyId);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    int storyId;
    TextBox titleBox;
    Button createButton;
    ScrollView scroll;
    DynamicArray<int> highlightIds;
    DynamicArray<Button> addButtons;
    float listTop;
};
