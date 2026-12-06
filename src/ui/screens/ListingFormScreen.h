#pragma once

#include <string>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ChoiceChips.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// ListingFormScreen - sell something (or, for the seller, edit a listing):
// title, price in rupees, description, category, condition and an optional
// picture chosen with the Windows file dialog. The MarketplaceManager
// checks every rule; a problem is shown under the form.
//
// The chosen picture is saved straight away (so it can be previewed). If
// the form is left without publishing, the picture is deleted again in the
// destructor - unless something else uses it.
class ListingFormScreen : public Screen
{
public:
    // listingId = -1 to create a new listing.
    ListingFormScreen(ScreenManager& screenManager, int listingId);
    ~ListingFormScreen() override;

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void choosePicture();
    void submit();

    int listingId;
    ScrollView scroll;
    TextBox titleBox;
    TextBox priceBox;
    TextBox descriptionBox;
    ChoiceChips categoryChips;
    ChoiceChips conditionChips;
    Button pictureButton;
    Button removePictureButton;
    Button submitButton;
    std::string imageName;        // the picture shown (saved), "" = none
    std::string unpublishedImage; // a picture saved by this form and not yet used
    bool published;
    std::string problem;
    float labelsY[6];
    float previewY;
};
