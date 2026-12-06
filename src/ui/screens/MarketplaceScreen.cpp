#include "ui/screens/MarketplaceScreen.h"

#include "core/TextParser.h"
#include "core/Theme.h"
#include "models/Listing.h"
#include "ui/screens/ListingDetailScreen.h"
#include "ui/screens/ListingFormScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float CARD_GAP = 12.0f;
static const float CARD_TEXT = 58.0f;

MarketplaceScreen::MarketplaceScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      searchBox("Search the marketplace"),
      maxPriceBox("Max Rs"),
      lastSearch(""),
      lastMaxPrice(""),
      listTop(0.0f)
{
    maxPriceBox.setMaxLength(8);
    viewChips.addOption("Browse");
    viewChips.addOption("My listings");
    viewChips.addOption("Interested");
    categoryChips.addOption("All");
    for (int i = 0; i < Listing::CATEGORY_COUNT; i++)
    {
        categoryChips.addOption(Listing::getCategoryName(i));
    }
    sortChips.addOption("Newest");
    sortChips.addOption("Price: low to high");
    sortChips.addOption("Price: high to low");
    refresh();
}

std::string MarketplaceScreen::getTitle() const
{
    return "Marketplace";
}

void MarketplaceScreen::addTopBarActions(TopBar& bar) const
{
    bar.setTextAction(0, "Sell");
}

void MarketplaceScreen::onTopBarAction(int slot)
{
    if (slot == 0)
    {
        manager.push(new ListingFormScreen(manager, -1));
    }
}

void MarketplaceScreen::onShow()
{
    refresh();
}

void MarketplaceScreen::refresh()
{
    AppServices& app = services();
    listingIds.clear();
    cards.clear();
    DynamicArray<Listing*> list;
    if (viewChips.getSelected() == MINE)
    {
        list = app.market.getListingsBy(app.me(), app.me());
    }
    else if (viewChips.getSelected() == INTERESTED)
    {
        list = app.market.getInterestedListings(app.me());
    }
    else
    {
        int maxPrice = -1;
        if (!TextParser::parseWholeNumber(maxPriceBox.getText(), maxPrice))
        {
            maxPrice = -1;   // empty or not a number: any price
        }
        list = app.market.browse(app.me(), categoryChips.getSelected() - 1, TextParser::trim(searchBox.getText()),
                                 maxPrice, sortChips.getSelected());
    }
    for (std::size_t i = 0; i < list.size(); i++)
    {
        listingIds.push_back(list[i]->getId());
        cards.push_back(Button("", Button::TEXT));
    }
    lastSearch = searchBox.getText();
    lastMaxPrice = maxPriceBox.getText();
}

void MarketplaceScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    y += viewChips.layoutChips(x, y, width) + Theme::SPACE_M;
    bool browsing = viewChips.getSelected() == BROWSE;
    searchBox.setVisible(browsing);
    maxPriceBox.setVisible(browsing);
    categoryChips.setVisible(browsing);
    sortChips.setVisible(browsing);
    if (browsing)
    {
        float priceWidth = 104.0f;
        searchBox.setBounds({ x, y, width - priceWidth - Theme::SPACE_S, 42.0f });
        maxPriceBox.setBounds({ x + width - priceWidth, y, priceWidth, 42.0f });
        y += 42.0f + Theme::SPACE_M;
        y += categoryChips.layoutChips(x, y, width) + Theme::SPACE_S;
        y += sortChips.layoutChips(x, y, width) + Theme::SPACE_M;
    }
    listTop = y;
    float cardWidth = (width - CARD_GAP) / 2.0f;
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        int column = static_cast<int>(i % 2);
        int row = static_cast<int>(i / 2);
        cards[i].setBounds({ x + column * (cardWidth + CARD_GAP), y + row * (cardWidth + CARD_TEXT + CARD_GAP),
                             cardWidth, cardWidth + CARD_TEXT });
    }
    y += ((cards.size() + 1) / 2) * (cardWidth + CARD_TEXT + CARD_GAP) + Theme::SPACE_L;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    viewChips.update();
    searchBox.update();
    maxPriceBox.update();
    categoryChips.update();
    sortChips.update();
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        cards[i].update();
    }
    scroll.endInput();

    if (viewChips.wasChanged() || categoryChips.wasChanged() || sortChips.wasChanged() ||
        searchBox.getText() != lastSearch || maxPriceBox.getText() != lastMaxPrice)
    {
        refresh();
        scroll.scrollToTop();
        return;
    }
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        if (cards[i].wasClicked())
        {
            manager.push(new ListingDetailScreen(manager, listingIds[i]));
            return;
        }
    }
}

void MarketplaceScreen::drawListingPicture(Rectangle area, const std::string& imageName, const std::string& category)
{
    const Theme& theme = Theme::current();
    if (!imageName.empty())
    {
        TextureCache::drawPicture(imageName, area);
        return;
    }
    Widget::drawRoundedRect(area, 12.0f, Widget::toRaylib(theme.getPrimarySoft()));
    Icons::draw(Icons::BOOKMARK, { area.x + area.width / 2.0f, area.y + area.height / 2.0f - 10.0f }, 28.0f,
                Widget::toRaylib(theme.getTextFaint()));
    Fonts::drawTextCentred(category, { area.x, area.y + area.height / 2.0f + 14.0f, area.width, 18.0f },
                           Theme::FONT_CAPTION, Widget::toRaylib(theme.getTextMuted()));
}

void MarketplaceScreen::drawStatusPill(float right, float y, int status)
{
    if (status == Listing::AVAILABLE)
    {
        return;
    }
    const Theme& theme = Theme::current();
    std::string text = Listing::getStatusName(status);
    float pillWidth = Fonts::measureWidth(text, Theme::FONT_CAPTION, true) + 16.0f;
    Rectangle pill = { right - pillWidth, y, pillWidth, 22.0f };
    Widget::drawRoundedRect(pill, 11.0f, Widget::toRaylib(theme.getBackground(), 0.9f));
    Fonts::drawTextCentred(text, pill, Theme::FONT_CAPTION, Widget::toRaylib(theme.getTextMain()), true);
}

void MarketplaceScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    scroll.beginDraw();
    viewChips.draw();
    searchBox.draw();
    maxPriceBox.draw();
    categoryChips.draw();
    sortChips.draw();
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        Rectangle card = cards[i].getBounds();
        if (card.y > area.y + area.height || card.y + card.height < area.y)
        {
            continue;
        }
        Listing* listing = app.market.findListing(listingIds[i]);
        if (listing == nullptr)
        {
            continue;
        }
        Rectangle picture = { card.x, card.y, card.width, card.width };
        drawListingPicture(picture, listing->getImageName(), Listing::getCategoryName(listing->getCategory()));
        if (cards[i].isHovered())
        {
            DrawRectangleRec(picture, Widget::toRaylib(theme.getTextMain(), 0.06f));
        }
        drawStatusPill(picture.x + picture.width - 6.0f, picture.y + 6.0f, listing->getStatus());
        Fonts::drawText(Listing::formatPrice(listing->getPrice()), card.x + 2.0f, picture.y + picture.height + 6.0f,
                        Theme::FONT_BODY, textMain, true);
        Fonts::drawText(Fonts::fitText(listing->getTitle(), card.width - 4.0f, Theme::FONT_META), card.x + 2.0f,
                        picture.y + picture.height + 26.0f, Theme::FONT_META, textMain);
        std::string meta = Listing::getConditionName(listing->getCondition()) + "  -  " +
                           listing->getCreatedAt().labelSince(Time::now());
        Fonts::drawText(Fonts::fitText(meta, card.width - 4.0f, Theme::FONT_CAPTION), card.x + 2.0f,
                        picture.y + picture.height + 43.0f, Theme::FONT_CAPTION, textMuted);
    }
    scroll.endDraw();
    scroll.draw();
    if (cards.empty())
    {
        bool browsing = viewChips.getSelected() == BROWSE;
        drawEmptyState({ area.x, listTop, area.width, area.y + area.height - listTop }, Icons::BOOKMARK,
                       browsing ? "Nothing for sale here" : "Nothing yet",
                       browsing ? "Try another search, or sell something with \"Sell\"."
                                : "Your listings and the items you asked about appear here.");
    }
}
