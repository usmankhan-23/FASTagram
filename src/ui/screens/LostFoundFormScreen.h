#pragma once

#include <string>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ChoiceChips.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// LostFoundFormScreen - report a lost or found item: what it is, where,
// category, colour, when (optional, "" = today) and a PRIVATE detail that
// only you see - you compare it with what a claimer tells you, so the
// rightful owner can prove the item is theirs. After publishing, the item
// opens with its possible matches.
class LostFoundFormScreen : public Screen
{
public:
    explicit LostFoundFormScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void submit();

    ScrollView scroll;
    ChoiceChips kindChips;   // 0 = I lost it, 1 = I found it
    TextBox nameBox;
    TextBox placeBox;
    TextBox detailsBox;
    ChoiceChips categoryChips;
    TextBox colourBox;
    TextBox whenBox;
    TextBox secretBox;
    Button submitButton;
    std::string problem;
    float labelsY[8];
};
