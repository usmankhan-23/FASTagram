#pragma once

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

// YourStoriesScreen - managing YOUR stories and highlights (S1-S4, R5).
//
// For every active story: its picture, when it was posted, the time left
// until it expires (S3), and how many views, reactions and replies it has.
// Buttons: Viewers (who saw it and their reactions), Highlight (add it to
// one), Delete. Below: your highlights with Edit. "Add a story" opens the
// story composer. Everything is asked from the managers every frame, so an
// expiring story disappears while the screen is open.
class YourStoriesScreen : public Screen
{
public:
    explicit YourStoriesScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void rebuildButtons(std::size_t storyCount, std::size_t highlightCount);

    ScrollView scroll;
    Button addButton;
    Button viewAllButton;
    DynamicArray<int> storyIds;
    DynamicArray<Button> viewerButtons;
    DynamicArray<Button> highlightButtons;
    DynamicArray<Button> deleteButtons;
    DynamicArray<float> storyY;
    DynamicArray<int> highlightIds;
    DynamicArray<Button> editButtons;
    DynamicArray<float> highlightY;
    float highlightTitleY;
    int pendingDeleteId;
};
