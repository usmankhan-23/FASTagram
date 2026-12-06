#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

// ModerationQueueScreen (admins) - every reported post, hidden ones first,
// then the most reported. For each: the text, who wrote it (admins see the
// author of an anonymous post, for accountability), the reasons and notes,
// and three actions: Open, Keep (approve) and Remove (a strike for the
// author; two strikes end anonymous posting for them).
class ModerationQueueScreen : public Screen
{
public:
    explicit ModerationQueueScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();

    ScrollView scroll;
    DynamicArray<int> postIds;
    DynamicArray<Button> openButtons;
    DynamicArray<Button> keepButtons;
    DynamicArray<Button> removeButtons;
    int removingPostId;   // waiting for the confirm dialog
};
