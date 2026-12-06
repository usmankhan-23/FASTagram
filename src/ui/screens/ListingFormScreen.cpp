#include "ui/screens/ListingFormScreen.h"

#include "core/ErrorState.h"
#include "core/TextParser.h"
#include "core/Theme.h"
#include "models/Listing.h"
#include "ui/screens/ListingDetailScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/NativeFilePicker.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/Widget.h"

static const float FIELD_HEIGHT = 42.0f;
static const float LABEL_HEIGHT = 22.0f;
static const float PREVIEW_SIZE = 120.0f;

ListingFormScreen::ListingFormScreen(ScreenManager& screenManager, int editedListingId)
    : Screen(screenManager),
      listingId(editedListingId),
      titleBox("What are you selling?"),
      priceBox("Price in rupees (0 = free)"),
      descriptionBox("Condition, edition, where to meet ..."),
      pictureButton("Choose picture", Button::SECONDARY),
      removePictureButton("Remove", Button::TEXT),
      submitButton(editedListingId == -1 ? "Publish listing" : "Save changes", Button::PRIMARY),
      imageName(""),
      unpublishedImage(""),
      published(false),
      problem(""),
      previewY(0.0f)
{
    titleBox.setMaxLength(Listing::MAX_TITLE_LENGTH);
    priceBox.setMaxLength(8);
    descriptionBox.setMaxLength(Listing::MAX_DESCRIPTION_LENGTH);
    for (int i = 0; i < Listing::CATEGORY_COUNT; i++)
    {
        categoryChips.addOption(Listing::getCategoryName(i));
    }
    for (int i = 0; i < Listing::CONDITION_COUNT; i++)
    {
        conditionChips.addOption(Listing::getConditionName(i));
    }
    for (int i = 0; i < 6; i++)
    {
        labelsY[i] = 0.0f;
    }
    conditionChips.setSelected(Listing::GOOD);
    Listing* listing = services().market.findListing(listingId);
    if (listing != nullptr)
    {
        titleBox.setText(listing->getTitle());
        priceBox.setText(std::to_string(listing->getPrice()));
        descriptionBox.setText(listing->getDescription());
        categoryChips.setSelected(listing->getCategory());
        conditionChips.setSelected(listing->getCondition());
        imageName = listing->getImageName();
    }
}

ListingFormScreen::~ListingFormScreen()
{
    // A picture saved for preview but never published must not stay behind.
    if (!published && !unpublishedImage.empty())
    {
        services().images.deleteIfUnused(unpublishedImage);
    }
}

std::string ListingFormScreen::getTitle() const
{
    return listingId == -1 ? "Sell an item" : "Edit listing";
}

void ListingFormScreen::choosePicture()
{
    std::string path;
    if (!NativeFilePicker::choosePicture(GetWindowHandle(), path, "Choose a picture of your item"))
    {
        return;   // Cancel
    }
    if (!IsFileExtension(path.c_str(), ".png;.jpg;.jpeg;.PNG;.JPG;.JPEG"))
    {
        manager.showToast("Only PNG and JPG pictures can be used.");
        return;
    }
    AppServices& app = services();
    Picture chosen = app.images.readPictureFile(path);
    if (chosen.isEmpty())
    {
        ErrorState::clear();
        manager.showToast("That picture could not be read.");
        return;
    }
    std::string saved = app.images.savePostPicture(chosen);   // made smaller and copied into the app
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    if (!unpublishedImage.empty())
    {
        app.images.deleteIfUnused(unpublishedImage);   // an earlier choice in this form
    }
    unpublishedImage = saved;
    imageName = saved;
}

void ListingFormScreen::submit()
{
    AppServices& app = services();
    int price = 0;
    if (!TextParser::parseWholeNumber(priceBox.getText(), price))
    {
        problem = "Enter the price as a whole number of rupees (0 = free).";
        return;
    }
    std::string title = TextParser::trim(titleBox.getText());
    std::string description = TextParser::trim(descriptionBox.getText());
    if (listingId == -1)
    {
        Listing* made = app.market.createListing(app.me(), title, description, price, categoryChips.getSelected(),
                                                 conditionChips.getSelected(), imageName);
        if (ErrorState::hasError() || made == nullptr)
        {
            problem = ErrorState::getMessage();
            ErrorState::clear();
            return;
        }
        published = true;
        manager.showToast("Your item is listed");
        manager.goBack();
        manager.push(new ListingDetailScreen(manager, made->getId()));
        return;
    }
    app.market.editListing(listingId, app.me(), title, description, price, categoryChips.getSelected(),
                           conditionChips.getSelected());
    if (!ErrorState::hasError())
    {
        app.market.setListingPicture(listingId, app.me(), imageName);
    }
    if (ErrorState::hasError())
    {
        problem = ErrorState::getMessage();
        ErrorState::clear();
        return;
    }
    published = true;
    manager.showToast("Listing updated");
    manager.goBack();
}

void ListingFormScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    TextBox* boxes[3] = { &titleBox, &priceBox, &descriptionBox };
    for (int i = 0; i < 3; i++)
    {
        labelsY[i] = y;
        y += LABEL_HEIGHT;
        boxes[i]->setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + Theme::SPACE_M;
    }
    labelsY[3] = y;
    y += LABEL_HEIGHT;
    y += categoryChips.layoutChips(x, y, width) + Theme::SPACE_M;
    labelsY[4] = y;
    y += LABEL_HEIGHT;
    y += conditionChips.layoutChips(x, y, width) + Theme::SPACE_M;
    labelsY[5] = y;
    y += LABEL_HEIGHT;
    previewY = y;
    pictureButton.setBounds({ x + PREVIEW_SIZE + Theme::SPACE_M, y + 20.0f, 150.0f, 38.0f });
    removePictureButton.setVisible(!imageName.empty());
    removePictureButton.setBounds({ x + PREVIEW_SIZE + Theme::SPACE_M, y + 66.0f, 90.0f, 32.0f });
    y += PREVIEW_SIZE + Theme::SPACE_L;
    submitButton.setBounds({ x, y, width, 44.0f });
    y += 44.0f + 70.0f;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    for (int i = 0; i < 3; i++)
    {
        boxes[i]->update();
    }
    categoryChips.update();
    conditionChips.update();
    pictureButton.update();
    removePictureButton.update();
    submitButton.update();
    scroll.endInput();

    if (pictureButton.wasClicked())
    {
        choosePicture();
        return;
    }
    if (removePictureButton.isVisible() && removePictureButton.wasClicked())
    {
        imageName = "";
        return;
    }
    if (submitButton.wasClicked())
    {
        submit();
    }
}

void ListingFormScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    scroll.beginDraw();
    static const char* labels[6] = { "Title", "Price (Rs)", "Description", "Category", "Condition", "Picture" };
    for (int i = 0; i < 6; i++)
    {
        Fonts::drawText(labels[i], x, labelsY[i], Theme::FONT_CAPTION + 1, textMuted, true);
    }
    titleBox.draw();
    priceBox.draw();
    descriptionBox.draw();
    categoryChips.draw();
    conditionChips.draw();
    Rectangle preview = { x, previewY, PREVIEW_SIZE, PREVIEW_SIZE };
    if (imageName.empty())
    {
        Widget::drawRoundedRect(preview, 12.0f, Widget::toRaylib(theme.getPrimarySoft()));
        Fonts::drawTextCentred("No picture", preview, Theme::FONT_CAPTION, textMuted);
    }
    else
    {
        TextureCache::drawPicture(imageName, preview);
    }
    pictureButton.draw();
    removePictureButton.draw();
    submitButton.draw();
    if (!problem.empty())
    {
        Rectangle button = submitButton.getBounds();
        DynamicArray<std::string> lines = Fonts::wrapText(problem, button.width, Theme::FONT_CAPTION + 1);
        for (std::size_t i = 0; i < lines.size() && i < 3; i++)
        {
            Fonts::drawText(lines[i], x, button.y + button.height + 8.0f + i * 17.0f, Theme::FONT_CAPTION + 1,
                            Widget::toRaylib(theme.getDanger()));
        }
    }
    scroll.endDraw();
    scroll.draw();
}
