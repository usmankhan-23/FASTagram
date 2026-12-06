#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ChoiceChips.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// MarketplaceScreen - the Campus Marketplace: browse items for sale as a
// grid, search them, filter by category and highest price, sort by newest
// or price, see your own listings or the ones you are interested in, and
// sell something new ("Sell" in the top bar). A card opens the listing.
class MarketplaceScreen : public Screen
{
public:
    explicit MarketplaceScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

    // A listing's picture, or a soft square with its category name.
    static void drawListingPicture(Rectangle area, const std::string& imageName, const std::string& category);
    // A small status pill ("Reserved", "Sold", ...); nothing for Available.
    static void drawStatusPill(float right, float y, int status);

private:
    enum View { BROWSE = 0, MINE = 1, INTERESTED = 2 };
    void refresh();

    ScrollView scroll;
    TextBox searchBox;
    TextBox maxPriceBox;
    ChoiceChips viewChips;
    ChoiceChips categoryChips;
    ChoiceChips sortChips;
    DynamicArray<int> listingIds;
    DynamicArray<Button> cards;
    std::string lastSearch;
    std::string lastMaxPrice;
    float listTop;
};
