#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// ListingDetailScreen - one marketplace listing.
//   - A buyer writes a first message and taps "Message seller": the
//     MarketplaceManager records the interest and sends it through the one
//     ChatManager, then the chat opens.
//   - The seller sees who is interested and moves the sale along:
//     Reserve for someone -> Mark sold, or Release; Withdraw / List again;
//     Edit (top bar) and Delete.
class ListingDetailScreen : public Screen
{
public:
    ListingDetailScreen(ScreenManager& screenManager, int listingId);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int DELETE_REQUEST = 1;
    bool isSeller() const;
    void refreshInterested();
    void showResult(const std::string& success);

    int listingId;
    bool gone;
    ScrollView scroll;
    Avatar sellerAvatar;
    TextBox messageBox;
    Button contactButton;
    Button soldButton;
    Button releaseButton;
    Button withdrawButton;
    Button relistButton;
    Button deleteButton;
    DynamicArray<int> interestedIds;
    DynamicArray<Button> reserveButtons;
    DynamicArray<Button> chatButtons;

    float pictureY;
    float infoY;
    float descriptionY;
    float sellerY;
    float interestedTitleY;
};
