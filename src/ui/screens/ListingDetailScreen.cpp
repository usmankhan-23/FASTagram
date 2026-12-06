#include "ui/screens/ListingDetailScreen.h"

#include "core/ErrorState.h"
#include "core/TextParser.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/Account.h"
#include "models/Listing.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/ListingFormScreen.h"
#include "ui/screens/MarketplaceScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 48.0f;

ListingDetailScreen::ListingDetailScreen(ScreenManager& screenManager, int shownListingId)
    : Screen(screenManager),
      listingId(shownListingId),
      gone(false),
      messageBox("Hi! Is it still available?"),
      contactButton("Message seller", Button::PRIMARY),
      soldButton("Mark as sold", Button::PRIMARY),
      releaseButton("Release reservation", Button::SECONDARY),
      withdrawButton("Withdraw listing", Button::SECONDARY),
      relistButton("List again", Button::PRIMARY),
      deleteButton("Delete listing", Button::DANGER_TEXT),
      pictureY(0.0f), infoY(0.0f), descriptionY(0.0f), sellerY(0.0f), interestedTitleY(0.0f)
{
    messageBox.setMaxLength(200);
    sellerAvatar.setClickable(true);
    refreshInterested();
}

bool ListingDetailScreen::isSeller() const
{
    Listing* listing = services().market.findListing(listingId);
    return listing != nullptr && listing->getSellerId() == services().me();
}

std::string ListingDetailScreen::getTitle() const
{
    return "Listing";
}

void ListingDetailScreen::addTopBarActions(TopBar& bar) const
{
    Listing* listing = services().market.findListing(listingId);
    if (isSeller() && listing != nullptr && listing->getStatus() != Listing::SOLD)
    {
        bar.setTextAction(0, "Edit");
    }
}

void ListingDetailScreen::onTopBarAction(int slot)
{
    if (slot == 0 && isSeller())
    {
        manager.push(new ListingFormScreen(manager, listingId));
    }
}

void ListingDetailScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId == DELETE_REQUEST && confirmed)
    {
        services().market.deleteListing(listingId, services().me());
        if (ErrorState::hasError())
        {
            showResult("");
            return;
        }
        manager.showToast("Listing deleted");
        gone = true;
    }
}

void ListingDetailScreen::onShow()
{
    refreshInterested();
}

void ListingDetailScreen::showResult(const std::string& success)
{
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
    }
    else if (!success.empty())
    {
        manager.showToast(success);
    }
    refreshInterested();
}

void ListingDetailScreen::refreshInterested()
{
    interestedIds.clear();
    reserveButtons.clear();
    chatButtons.clear();
    Listing* listing = services().market.findListing(listingId);
    if (listing == nullptr || !isSeller())
    {
        return;
    }
    const DynamicArray<int>& ids = listing->getInterestedIds();
    for (std::size_t i = 0; i < ids.size(); i++)
    {
        if (services().users.findAccount(ids[i]) == nullptr ||
            services().users.isBlockedEitherWay(services().me(), ids[i]))
        {
            continue;
        }
        interestedIds.push_back(ids[i]);
        reserveButtons.push_back(Button("Reserve", Button::CHIP));
        chatButtons.push_back(Button("Chat", Button::CHIP));
    }
}

void ListingDetailScreen::update(Rectangle area)
{
    AppServices& app = services();
    Listing* listing = app.market.findVisibleListing(listingId, app.me());
    if (gone || listing == nullptr)
    {
        if (!gone)
        {
            manager.showToast("This listing is no longer available.");
        }
        manager.goBack();
        return;
    }
    bool seller = isSeller();
    Listing::Status status = listing->getStatus();

    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    pictureY = y;
    float pictureSize = width * 0.72f;
    y += pictureSize + Theme::SPACE_M;
    infoY = y;
    y += 76.0f;
    DynamicArray<std::string> lines = Fonts::wrapText(listing->getDescription(), width, Theme::FONT_BODY);
    descriptionY = y;
    y += lines.size() * 21.0f + Theme::SPACE_M;
    sellerY = y;
    sellerAvatar.setBounds({ x, y, 36.0f, 36.0f });
    y += 36.0f + Theme::SPACE_L;

    // Buyer: write and send.
    bool canContact = !seller && listing->isActive();
    messageBox.setVisible(canContact);
    contactButton.setVisible(canContact);
    if (canContact)
    {
        messageBox.setBounds({ x, y, width, 42.0f });
        y += 42.0f + Theme::SPACE_S;
        contactButton.setBounds({ x, y, width, 42.0f });
        y += 42.0f + Theme::SPACE_M;
    }

    // Seller: the sale steps that are allowed from the current status.
    soldButton.setVisible(seller && (status == Listing::AVAILABLE || status == Listing::RESERVED));
    releaseButton.setVisible(seller && status == Listing::RESERVED);
    withdrawButton.setVisible(seller && (status == Listing::AVAILABLE || status == Listing::RESERVED));
    relistButton.setVisible(seller && status == Listing::WITHDRAWN);
    deleteButton.setVisible(seller);
    Button* steps[5] = { &soldButton, &releaseButton, &relistButton, &withdrawButton, &deleteButton };
    for (int i = 0; i < 5; i++)
    {
        if (steps[i]->isVisible())
        {
            steps[i]->setBounds({ x, y, width, 40.0f });
            y += 40.0f + Theme::SPACE_S;
        }
    }
    interestedTitleY = y + Theme::SPACE_S;
    y = interestedTitleY + 28.0f;
    for (std::size_t i = 0; i < interestedIds.size(); i++)
    {
        reserveButtons[i].setVisible(seller && status == Listing::AVAILABLE);
        reserveButtons[i].setBounds({ x + width - 150.0f, y + 8.0f, 80.0f, 32.0f });
        chatButtons[i].setBounds({ x + width - 64.0f, y + 8.0f, 64.0f, 32.0f });
        y += ROW_HEIGHT;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    sellerAvatar.update();
    messageBox.update();
    contactButton.update();
    for (int i = 0; i < 5; i++)
    {
        steps[i]->update();
    }
    for (std::size_t i = 0; i < interestedIds.size(); i++)
    {
        reserveButtons[i].update();
        chatButtons[i].update();
    }
    scroll.endInput();

    if (sellerAvatar.wasClicked())
    {
        openProfile(listing->getSellerId());
        return;
    }
    if (contactButton.isVisible() && (contactButton.wasClicked() || messageBox.wasSubmitted()))
    {
        Chat* chat = app.market.contactSeller(listingId, app.me(), TextParser::trim(messageBox.getText()));
        if (ErrorState::hasError() || chat == nullptr)
        {
            showResult("");
            return;
        }
        messageBox.setText("");
        manager.showToast("Message sent to the seller");
        manager.push(new ChatScreen(manager, chat->getId()));
        return;
    }
    if (soldButton.isVisible() && soldButton.wasClicked())
    {
        app.market.markSold(listingId, app.me());
        showResult("Marked as sold");
        return;
    }
    if (releaseButton.isVisible() && releaseButton.wasClicked())
    {
        app.market.releaseReservation(listingId, app.me());
        showResult("The item is available again");
        return;
    }
    if (withdrawButton.isVisible() && withdrawButton.wasClicked())
    {
        app.market.withdraw(listingId, app.me());
        showResult("Listing withdrawn - only you can see it now");
        return;
    }
    if (relistButton.isVisible() && relistButton.wasClicked())
    {
        app.market.relist(listingId, app.me());
        showResult("Listed again");
        return;
    }
    if (deleteButton.isVisible() && deleteButton.wasClicked())
    {
        manager.askToConfirm(this, DELETE_REQUEST, "Delete this listing?", "It disappears for everyone. This cannot be undone.",
                             "Delete", true);
        return;
    }
    for (std::size_t i = 0; i < interestedIds.size(); i++)
    {
        if (reserveButtons[i].isVisible() && reserveButtons[i].wasClicked())
        {
            app.market.reserve(listingId, app.me(), interestedIds[i]);
            showResult("Reserved - they have been notified");
            return;
        }
        if (chatButtons[i].wasClicked())
        {
            Chat* chat = app.chats.openChat(app.me(), interestedIds[i]);
            if (ErrorState::hasError() || chat == nullptr)
            {
                showResult("");
                return;
            }
            manager.push(new ChatScreen(manager, chat->getId()));
            return;
        }
    }
}

void ListingDetailScreen::draw(Rectangle area) const
{
    AppServices& app = services();
    Listing* listing = app.market.findListing(listingId);
    if (listing == nullptr || gone)
    {
        return;
    }
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    scroll.beginDraw();

    float pictureSize = width * 0.72f;
    Rectangle picture = { x + (width - pictureSize) / 2.0f, pictureY, pictureSize, pictureSize };
    MarketplaceScreen::drawListingPicture(picture, listing->getImageName(),
                                          Listing::getCategoryName(listing->getCategory()));
    MarketplaceScreen::drawStatusPill(picture.x + picture.width - 8.0f, picture.y + 8.0f, listing->getStatus());

    Fonts::drawTitle(Listing::formatPrice(listing->getPrice()), x, infoY, Theme::FONT_HEADING, textMain);
    Fonts::drawText(Fonts::fitText(listing->getTitle(), width, Theme::FONT_EMPHASIS, true), x, infoY + 32.0f,
                    Theme::FONT_EMPHASIS, textMain, true);
    std::string meta = Listing::getCategoryName(listing->getCategory()) + "  -  " +
                       Listing::getConditionName(listing->getCondition()) + "  -  listed " +
                       listing->getCreatedAt().labelSince(Time::now());
    Fonts::drawText(Fonts::fitText(meta, width, Theme::FONT_META), x, infoY + 54.0f, Theme::FONT_META, textMuted);

    DynamicArray<std::string> lines = Fonts::wrapText(listing->getDescription(), width, Theme::FONT_BODY);
    for (std::size_t i = 0; i < lines.size(); i++)
    {
        Fonts::drawText(lines[i], x, descriptionY + i * 21.0f, Theme::FONT_BODY, textMain);
    }

    Account* seller = app.users.findAccount(listing->getSellerId());
    std::string sellerName = seller == nullptr ? "Deleted account" : seller->getDisplayName();
    Avatar avatarCopy = sellerAvatar;
    avatarCopy.setName(sellerName);
    avatarCopy.setImage(seller == nullptr ? "" : seller->getAvatarName());
    avatarCopy.draw();
    Fonts::drawText(isSeller() ? "Your listing" : "Sold by " + sellerName, x + 46.0f, sellerY + 3.0f,
                    Theme::FONT_BODY, textMain, true);
    int active = app.market.countActiveListingsBy(listing->getSellerId());
    Fonts::drawText(std::to_string(active) + " active listings", x + 46.0f, sellerY + 21.0f, Theme::FONT_CAPTION, textMuted);

    messageBox.draw();
    contactButton.draw();
    if (!isSeller() && listing->getStatus() == Listing::RESERVED)
    {
        std::string note = listing->getBuyerId() == app.me() ? "Reserved for you - arrange the hand-over in your chat."
                                                             : "Reserved for someone else. You can still ask.";
        Fonts::drawText(note, x, contactButton.getBounds().y + 48.0f, Theme::FONT_CAPTION, textMuted);
    }
    if (!isSeller() && listing->getStatus() == Listing::SOLD)
    {
        Fonts::drawText(listing->getBuyerId() == app.me() ? "You bought this item." : "This item has been sold.", x,
                        sellerY + 52.0f, Theme::FONT_BODY, textMuted);
    }
    soldButton.draw();
    releaseButton.draw();
    relistButton.draw();
    withdrawButton.draw();
    deleteButton.draw();

    if (isSeller())
    {
        std::string title = "INTERESTED (" + std::to_string(interestedIds.size()) + ")";
        if (listing->getStatus() == Listing::RESERVED)
        {
            Account* buyer = app.users.findAccount(listing->getBuyerId());
            title += "  -  RESERVED FOR " + (buyer == nullptr ? std::string("?") : buyer->getDisplayName());
        }
        drawSectionTitle(title, x, interestedTitleY);
        float rowY = interestedTitleY + 28.0f;
        for (std::size_t i = 0; i < interestedIds.size(); i++)
        {
            Account* person = app.users.findAccount(interestedIds[i]);
            std::string name = person == nullptr ? "?" : person->getDisplayName();
            Fonts::drawText(Fonts::fitText(name, width - 160.0f, Theme::FONT_BODY), x, rowY + 14.0f, Theme::FONT_BODY,
                            textMain);
            reserveButtons[i].draw();
            chatButtons[i].draw();
            UiDraw::hairline(x, rowY + ROW_HEIGHT - 1.0f, width);
            rowY += ROW_HEIGHT;
        }
        if (interestedIds.empty())
        {
            Fonts::drawText("Nobody has asked yet.", x, rowY, Theme::FONT_BODY, textMuted);
        }
    }
    scroll.endDraw();
    scroll.draw();
}
