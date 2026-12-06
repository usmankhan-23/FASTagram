#include "services/MarketplaceManager.h"

#include <fstream>

#include "core/ErrorState.h"
#include "core/TextParser.h"

MarketplaceManager::MarketplaceManager(EventHub& eventHub, const UserManager& userManager, ChatManager& chatManager,
                                       ImageStore& imageStore)
    : events(eventHub),
      users(userManager),
      chats(chatManager),
      images(imageStore),
      listingsChanged(false)
{
}

MarketplaceManager::~MarketplaceManager()
{
    for (std::size_t i = 0; i < listings.size(); i++)
    {
        delete listings[i];
    }
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool MarketplaceManager::loadListings(const FileManager& files)
{
    bool fileFound = files.fileExists("market.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("market.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open market.dat.");
        return false;
    }
    std::int32_t version = 0;
    int count = files.readHeader(in, MARKET_FILE_VERSION, version);
    if (ErrorState::hasError())
    {
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (ErrorState::hasError())
        {
            return false;
        }
        if (tag != Listing::TAG_LISTING)
        {
            ErrorState::report(ErrorState::FILE, "market.dat: unknown record tag " + std::to_string(tag) + ".");
            return false;
        }
        Listing* listing = new Listing();
        files.readRecordInto(bytes, *listing, "market.dat");
        if (ErrorState::hasError())
        {
            delete listing;
            return false;
        }
        if (users.findAccount(listing->getSellerId()) == nullptr)
        {
            delete listing;   // the seller is gone
            listingsChanged = true;
            continue;
        }
        listings.push_back(listing);
    }
    return true;
}

void MarketplaceManager::saveListings(const FileManager& files)
{
    std::ofstream out(files.getTempFilePath("market.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(listings.size()), MARKET_FILE_VERSION);
    for (std::size_t i = 0; i < listings.size(); i++)
    {
        files.writeRecord(out, Listing::TAG_LISTING, *listings[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write market.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;
    }
    files.replaceWithTempFile("market.dat");
    if (!ErrorState::hasError())
    {
        listingsChanged = false;
    }
}

bool MarketplaceManager::haveListingsChanged() const
{
    return listingsChanged;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

Listing* MarketplaceManager::findListing(int listingId) const
{
    for (std::size_t i = 0; i < listings.size(); i++)
    {
        if (listings[i]->getId() == listingId)
        {
            return listings[i];
        }
    }
    return nullptr;
}

Listing* MarketplaceManager::findOwnListing(int listingId, int byAccountId) const
{
    Listing* listing = findListing(listingId);
    if (listing == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This listing no longer exists.");
        return nullptr;
    }
    if (listing->getSellerId() != byAccountId)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only the seller can change this listing.");
        return nullptr;
    }
    return listing;
}

void MarketplaceManager::publishStatus(const Listing& listing, int actorId, int recipientId, const std::string& detail)
{
    events.publish(InteractionEvent(InteractionEvent::LISTING_STATUS_CHANGED, actorId, recipientId, -1,
                                    detail + " " + listing.getTitle()));
}

void MarketplaceManager::eraseAt(std::size_t index)
{
    std::string picture = listings[index]->getImageName();
    delete listings[index];
    listings.erase(listings.begin() + index);
    listingsChanged = true;
    if (!picture.empty())
    {
        images.deleteIfUnused(picture);   // only if no post or message uses it
    }
}

int MarketplaceManager::countActiveListingsBy(int sellerId) const
{
    int count = 0;
    for (std::size_t i = 0; i < listings.size(); i++)
    {
        if (listings[i]->getSellerId() == sellerId && listings[i]->isActive())
        {
            count++;
        }
    }
    return count;
}

// ---------------------------------------------------------------------------
// Selling
// ---------------------------------------------------------------------------

Listing* MarketplaceManager::createListing(int sellerId, const std::string& title, const std::string& description,
                                           int price, int category, int condition, const std::string& imageName)
{
    if (users.findAccount(sellerId) == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "Please sign in first.");
        return nullptr;
    }
    if (category < 0 || category >= Listing::CATEGORY_COUNT || condition < 0 ||
        condition >= Listing::CONDITION_COUNT)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a category and condition.");
        return nullptr;
    }
    if (countActiveListingsBy(sellerId) >= MAX_ACTIVE_LISTINGS)
    {
        ErrorState::report(ErrorState::VALIDATION, "You can have at most " + std::to_string(MAX_ACTIVE_LISTINGS) +
                                                       " active listings. Mark some as sold or withdraw them first.");
        return nullptr;
    }
    Listing* listing = new Listing(sellerId, title, description, price, static_cast<Listing::Category>(category),
                                   static_cast<Listing::Condition>(condition), imageName);
    if (ErrorState::hasError())
    {
        delete listing;
        return nullptr;
    }
    listings.push_back(listing);
    listingsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::LISTING_CREATED, sellerId, -1, -1, title));
    return listing;
}

void MarketplaceManager::editListing(int listingId, int byAccountId, const std::string& title,
                                     const std::string& description, int price, int category, int condition)
{
    Listing* listing = findOwnListing(listingId, byAccountId);
    if (listing == nullptr)
    {
        return;
    }
    if (category < 0 || category >= Listing::CATEGORY_COUNT || condition < 0 ||
        condition >= Listing::CONDITION_COUNT)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a category and condition.");
        return;
    }
    listing->edit(title, description, price, static_cast<Listing::Category>(category),
                  static_cast<Listing::Condition>(condition));
    if (!ErrorState::hasError())
    {
        listingsChanged = true;
    }
}

void MarketplaceManager::setListingPicture(int listingId, int byAccountId, const std::string& imageName)
{
    Listing* listing = findOwnListing(listingId, byAccountId);
    if (listing == nullptr)
    {
        return;
    }
    std::string old = listing->getImageName();
    listing->setImageName(imageName);
    listingsChanged = true;
    if (!old.empty() && old != imageName)
    {
        images.deleteIfUnused(old);
    }
}

void MarketplaceManager::reserve(int listingId, int byAccountId, int buyerId)
{
    Listing* listing = findOwnListing(listingId, byAccountId);
    if (listing == nullptr)
    {
        return;
    }
    if (!listing->isInterested(buyerId))
    {
        ErrorState::report(ErrorState::VALIDATION, "You can only reserve for someone who is interested.");
        return;
    }
    if (users.isBlockedEitherWay(byAccountId, buyerId))
    {
        ErrorState::report(ErrorState::VALIDATION, "You cannot reserve for this person.");
        return;
    }
    listing->reserveFor(buyerId);
    if (ErrorState::hasError())
    {
        return;
    }
    listingsChanged = true;
    publishStatus(*listing, byAccountId, buyerId, "reserved");
}

void MarketplaceManager::releaseReservation(int listingId, int byAccountId)
{
    Listing* listing = findOwnListing(listingId, byAccountId);
    if (listing == nullptr)
    {
        return;
    }
    int buyer = listing->getBuyerId();
    listing->releaseReservation();
    if (ErrorState::hasError())
    {
        return;
    }
    listingsChanged = true;
    publishStatus(*listing, byAccountId, buyer, "released the reservation of");
}

void MarketplaceManager::markSold(int listingId, int byAccountId)
{
    Listing* listing = findOwnListing(listingId, byAccountId);
    if (listing == nullptr)
    {
        return;
    }
    listing->markSold();
    if (ErrorState::hasError())
    {
        return;
    }
    listingsChanged = true;
    publishStatus(*listing, byAccountId, listing->getBuyerId(), "sold");
}

void MarketplaceManager::withdraw(int listingId, int byAccountId)
{
    Listing* listing = findOwnListing(listingId, byAccountId);
    if (listing == nullptr)
    {
        return;
    }
    int buyer = listing->getBuyerId();
    listing->withdraw();
    if (ErrorState::hasError())
    {
        return;
    }
    listingsChanged = true;
    publishStatus(*listing, byAccountId, buyer, "withdrew");
}

void MarketplaceManager::relist(int listingId, int byAccountId)
{
    Listing* listing = findOwnListing(listingId, byAccountId);
    if (listing == nullptr)
    {
        return;
    }
    if (countActiveListingsBy(byAccountId) >= MAX_ACTIVE_LISTINGS)
    {
        ErrorState::report(ErrorState::VALIDATION, "You already have the most active listings allowed.");
        return;
    }
    listing->relist();
    if (!ErrorState::hasError())
    {
        listingsChanged = true;
        publishStatus(*listing, byAccountId, -1, "listed again");
    }
}

void MarketplaceManager::deleteListing(int listingId, int byAccountId)
{
    if (findOwnListing(listingId, byAccountId) == nullptr)
    {
        return;
    }
    for (std::size_t i = 0; i < listings.size(); i++)
    {
        if (listings[i]->getId() == listingId)
        {
            eraseAt(i);
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Buying
// ---------------------------------------------------------------------------

Chat* MarketplaceManager::contactSeller(int listingId, int buyerId, const std::string& message)
{
    Listing* listing = findVisibleListing(listingId, buyerId);
    if (listing == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This listing is not available.");
        return nullptr;
    }
    if (listing->getSellerId() == buyerId)
    {
        ErrorState::report(ErrorState::VALIDATION, "This is your own listing.");
        return nullptr;
    }
    if (!listing->isActive())
    {
        ErrorState::report(ErrorState::VALIDATION, "This item is no longer for sale.");
        return nullptr;
    }
    Chat* chat = chats.openChat(buyerId, listing->getSellerId());
    if (ErrorState::hasError() || chat == nullptr)
    {
        return nullptr;
    }
    std::string text = message.empty() ? "Hi! Is it still available?" : message;
    chats.sendText(chat->getId(), buyerId, "[Marketplace] " + listing->getTitle() + " (" +
                                               Listing::formatPrice(listing->getPrice()) + "): " + text);
    if (ErrorState::hasError())
    {
        return nullptr;
    }
    bool firstTime = !listing->isInterested(buyerId);
    listing->addInterested(buyerId);
    listingsChanged = true;
    if (firstTime)
    {
        events.publish(InteractionEvent(InteractionEvent::LISTING_INTEREST, buyerId, listing->getSellerId(), -1,
                                        listing->getTitle()));
    }
    return chat;
}

// ---------------------------------------------------------------------------
// Questions
// ---------------------------------------------------------------------------

Listing* MarketplaceManager::findVisibleListing(int listingId, int viewerId) const
{
    Listing* listing = findListing(listingId);
    if (listing == nullptr || users.isBlockedEitherWay(viewerId, listing->getSellerId()))
    {
        return nullptr;
    }
    bool involved = listing->getSellerId() == viewerId || listing->getBuyerId() == viewerId ||
                    listing->isInterested(viewerId);
    if (!listing->isActive() && !involved)
    {
        return nullptr;
    }
    return listing;
}

DynamicArray<Listing*> MarketplaceManager::browse(int viewerId, int category, const std::string& text, int maxPrice,
                                                  int sort) const
{
    DynamicArray<Listing*> result;
    // Newest first: walk the list backwards.
    for (std::size_t i = listings.size(); i > 0; i--)
    {
        Listing* listing = listings[i - 1];
        if (!listing->isActive() || users.isBlockedEitherWay(viewerId, listing->getSellerId()))
        {
            continue;
        }
        if (category != ANY_CATEGORY && listing->getCategory() != category)
        {
            continue;
        }
        if (maxPrice >= 0 && listing->getPrice() > maxPrice)
        {
            continue;
        }
        if (!text.empty() && !TextParser::containsIgnoringCase(listing->getSearchText(), text))
        {
            continue;
        }
        result.push_back(listing);
    }
    if (sort == PRICE_LOW || sort == PRICE_HIGH)
    {
        // Insertion sort by price (stable, so equal prices stay newest first).
        for (std::size_t i = 1; i < result.size(); i++)
        {
            for (std::size_t j = i; j > 0; j--)
            {
                int before = result[j - 1]->getPrice();
                int now = result[j]->getPrice();
                bool swap = sort == PRICE_LOW ? now < before : now > before;
                if (!swap)
                {
                    break;
                }
                Listing* swapListing = result[j];
                result[j] = result[j - 1];
                result[j - 1] = swapListing;
            }
        }
    }
    return result;
}

DynamicArray<Listing*> MarketplaceManager::getListingsBy(int sellerId, int viewerId) const
{
    DynamicArray<Listing*> result;
    if (users.isBlockedEitherWay(viewerId, sellerId))
    {
        return result;
    }
    for (std::size_t i = listings.size(); i > 0; i--)
    {
        Listing* listing = listings[i - 1];
        if (listing->getSellerId() == sellerId && (sellerId == viewerId || listing->isActive()))
        {
            result.push_back(listing);
        }
    }
    return result;
}

DynamicArray<Listing*> MarketplaceManager::getInterestedListings(int buyerId) const
{
    DynamicArray<Listing*> result;
    for (std::size_t i = listings.size(); i > 0; i--)
    {
        Listing* listing = listings[i - 1];
        if (listing->isInterested(buyerId) && !users.isBlockedEitherWay(buyerId, listing->getSellerId()))
        {
            result.push_back(listing);
        }
    }
    return result;
}

bool MarketplaceManager::usesImage(const std::string& imageName) const
{
    for (std::size_t i = 0; i < listings.size(); i++)
    {
        if (listings[i]->getImageName() == imageName)
        {
            return true;
        }
    }
    return false;
}

void MarketplaceManager::onEvent(const InteractionEvent& event)
{
    if (event.getKind() == InteractionEvent::ACCOUNT_DELETED)
    {
        int gone = event.getActorId();
        for (std::size_t i = 0; i < listings.size();)
        {
            if (listings[i]->getSellerId() == gone)
            {
                eraseAt(i);
            }
            else
            {
                listings[i]->removeAccount(gone);
                listingsChanged = true;
                i++;
            }
        }
    }
    else if (event.getKind() == InteractionEvent::BLOCKED)
    {
        // A reservation between the two people ends (handbook section 7:
        // blocked people have nothing more to do with each other).
        int first = event.getActorId();
        int second = event.getTargetAccountId();
        for (std::size_t i = 0; i < listings.size(); i++)
        {
            Listing* listing = listings[i];
            bool between = (listing->getSellerId() == first && listing->getBuyerId() == second) ||
                           (listing->getSellerId() == second && listing->getBuyerId() == first);
            if (between && listing->getStatus() == Listing::RESERVED)
            {
                listing->releaseReservation();
                listingsChanged = true;
            }
            if (listing->getSellerId() == first)
            {
                listing->removeAccount(second);
            }
            else if (listing->getSellerId() == second)
            {
                listing->removeAccount(first);
            }
        }
    }
}
