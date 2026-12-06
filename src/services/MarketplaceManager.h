#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "models/Chat.h"
#include "models/Listing.h"
#include "services/ChatManager.h"
#include "services/FileManager.h"
#include "services/ImageStore.h"
#include "services/ImageUser.h"
#include "services/UserManager.h"

// MarketplaceManager - the Campus Marketplace: listings, browsing, search
// and filters, managing your own listings, contacting the seller, and the
// sale workflow (interested -> reserved -> sold).
//
// OWNERSHIP: every Listing* is created with "new" and deleted by this
// manager. Stored in market.dat (optional: older data has none).
//
// CONTACTING THE SELLER uses the ONE ChatManager: "I'm interested" opens
// (or continues) the normal chat with the seller and sends a first message
// about the listing - there is no second messaging system. Whether that
// becomes a message request (M5) is decided by the ChatManager as usual.
//
// WHO MAY DO WHAT: only the seller edits, reserves, sells, withdraws,
// relists or deletes; only a buyer who said "I'm interested" can be the one
// a listing is reserved for. The Listing itself refuses steps in the wrong
// order (see Listing.h). Blocked people never see each other's listings.
//
// It is an ImageUser (listing pictures are kept while a listing uses them)
// and LISTENS for ACCOUNT_DELETED (the seller's listings go; the account's
// interest and reservations are removed) and BLOCKED (a reservation
// between the two is released).
//
// NOTE ON PAYMENT: money never moves through FASTagram. "Sold" is recorded
// by the seller after the hand-over; real payments would need a backend.
class MarketplaceManager : public InteractionListener, public ImageUser
{
public:
    static const std::int32_t MARKET_FILE_VERSION = 1;
    static const int MAX_ACTIVE_LISTINGS = 20;   // per seller
    static const int ANY_CATEGORY = -1;
    enum Sort { NEWEST = 0, PRICE_LOW = 1, PRICE_HIGH = 2 };

    MarketplaceManager(EventHub& eventHub, const UserManager& userManager, ChatManager& chatManager,
                       ImageStore& imageStore);
    ~MarketplaceManager() override;
    MarketplaceManager(const MarketplaceManager&) = delete;
    MarketplaceManager& operator=(const MarketplaceManager&) = delete;

    // --- Files ---
    bool loadListings(const FileManager& files);   // false (no error) if there is no market.dat
    void saveListings(const FileManager& files);
    bool haveListingsChanged() const;

    // --- Selling ---
    Listing* createListing(int sellerId, const std::string& title, const std::string& description, int price,
                           int category, int condition, const std::string& imageName);
    void editListing(int listingId, int byAccountId, const std::string& title, const std::string& description,
                     int price, int category, int condition);
    void setListingPicture(int listingId, int byAccountId, const std::string& imageName);
    void reserve(int listingId, int byAccountId, int buyerId);
    void releaseReservation(int listingId, int byAccountId);
    void markSold(int listingId, int byAccountId);
    void withdraw(int listingId, int byAccountId);
    void relist(int listingId, int byAccountId);
    void deleteListing(int listingId, int byAccountId);

    // --- Buying ---
    // Records the interest and sends "message" to the seller in the normal
    // chat (a default text if empty). Returns the chat, or nullptr with a
    // validation error.
    Chat* contactSeller(int listingId, int buyerId, const std::string& message);

    // --- Questions ---
    Listing* findListing(int listingId) const;
    // Only if the viewer may see it (not blocked; active, or their own /
    // reserved for them / sold to them).
    Listing* findVisibleListing(int listingId, int viewerId) const;
    // Active listings for browsing; text matches title, description, category.
    // maxPrice -1 = any price.
    DynamicArray<Listing*> browse(int viewerId, int category, const std::string& text, int maxPrice,
                                  int sort) const;
    // The seller sees every listing of theirs; others only the active ones.
    DynamicArray<Listing*> getListingsBy(int sellerId, int viewerId) const;
    DynamicArray<Listing*> getInterestedListings(int buyerId) const;
    int countActiveListingsBy(int sellerId) const;

    bool usesImage(const std::string& imageName) const override;
    void onEvent(const InteractionEvent& event) override;

private:
    Listing* findOwnListing(int listingId, int byAccountId) const;   // reports why if not allowed
    void publishStatus(const Listing& listing, int actorId, int recipientId, const std::string& detail);
    void eraseAt(std::size_t index);

    EventHub& events;
    const UserManager& users;
    ChatManager& chats;
    ImageStore& images;
    DynamicArray<Listing*> listings;   // oldest first
    bool listingsChanged;
};
