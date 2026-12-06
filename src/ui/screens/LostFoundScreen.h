#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ChoiceChips.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// LostFoundScreen - Lost and Found 2.0: every reported item, filtered by
// kind (lost / found), category and status (open only or everything), and
// searched by text. "Report" opens the form; a row opens the item with its
// claims and possible matches. "My claims" lists the claims you made.
class LostFoundScreen : public Screen
{
public:
    explicit LostFoundScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

    // A coloured pill "Lost" / "Found" / "Returned" (used by the detail screen too).
    static void drawKindPill(float x, float y, bool lost, bool claimed);

private:
    void refresh();

    ScrollView scroll;
    TextBox searchBox;
    ChoiceChips kindChips;       // All, Lost, Found, My claims
    ChoiceChips categoryChips;   // Any + the ItemInfo categories
    ChoiceChips statusChips;     // Open, Everything
    std::string lastSearch;
    DynamicArray<int> postIds;   // items (or, for "My claims", the claimed items)
    DynamicArray<int> claimIds;  // "My claims" only: the claim on each row
    DynamicArray<Button> rows;
    float listTop;
};
