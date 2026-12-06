#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "core/Time.h"
#include "models/Claim.h"
#include "models/ItemInfo.h"
#include "models/LostFoundPost.h"
#include "services/FileManager.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "services/VisibilityRule.h"

// LostFoundManager - Lost and Found 2.0: richer item reports, search and
// filters, CLAIMS with a resolution step, and MATCHING lost items with
// found ones.
//
// The item itself is still a LostFoundPost (X4) - it appears on the campus
// board, in search and in feeds. This manager adds the ItemInfo (category,
// colour, when, a private identifying detail) and the Claims, both stored
// in lostfound.dat (optional: older data has none).
//
// RESOLUTION (a defined order): someone CLAIMS an open item ("This is mine"
// / "I found it") -> the poster ACCEPTS one claim (the post's own claim()
// step marks the item resolved, every other waiting claim is not accepted)
// or REJECTS it. Every step is notified through the EventHub.
//
// MATCHING: a lost item is compared with every open FOUND item (and the
// other way round) and scored by meaningful signals: the same category,
// shared words in the name and details, the same place, the same colour and
// how close the two dates are. Only matches above a threshold are shown.
//
// OWNERSHIP: every ItemInfo* and Claim* is created with "new" and deleted
// here. LISTENS for POST_DELETED and ACCOUNT_DELETED.
class LostFoundManager : public InteractionListener
{
public:
    static const std::int32_t LOSTFOUND_FILE_VERSION = 1;
    static const int MIN_MATCH_SCORE = 35;
    static const int MAX_PENDING_CLAIMS = 5;   // per person at one time (abuse prevention)
    enum KindFilter { ANY_KIND = -1, FOUND_ONLY = 0, LOST_ONLY = 1 };
    static const int ANY_CATEGORY = -1;

    LostFoundManager(EventHub& eventHub, PostManager& postManager, const UserManager& userManager,
                     const VisibilityRule& visibilityRule);
    ~LostFoundManager() override;
    LostFoundManager(const LostFoundManager&) = delete;
    LostFoundManager& operator=(const LostFoundManager&) = delete;

    // --- Files ---
    bool loadItems(const FileManager& files);   // false (no error) if there is no lostfound.dat
    void saveItems(const FileManager& files);
    bool haveItemsChanged() const;

    // --- Reporting an item ---
    // happenedText: "" (today) or "YYYY-MM-DD HH:MM".
    LostFoundPost* reportItem(int posterId, bool lost, const std::string& itemName, const std::string& place,
                              const std::string& details, int category, const std::string& colour,
                              const std::string& happenedText, const std::string& privateDetail);
    LostFoundPost* findItem(int postId) const;
    // A copy with the defaults for an older item. The private detail is
    // left EMPTY unless the viewer posted the item.
    ItemInfo getInfo(int postId, int viewerId) const;

    // --- Claims ---
    Claim* submitClaim(int postId, int claimantId, const std::string& message);
    void withdrawClaim(int claimId, int claimantId);
    void acceptClaim(int claimId, int posterId);
    void rejectClaim(int claimId, int posterId);
    // The poster sees every claim on the item; anyone else only their own.
    DynamicArray<Claim*> getClaimsFor(int postId, int viewerId) const;
    DynamicArray<Claim*> getClaimsBy(int claimantId) const;
    int countPendingClaimsFor(int postId) const;
    Claim* findClaim(int claimId) const;

    // --- Browsing and matching ---
    // Newest first. kind: ANY_KIND, FOUND_ONLY or LOST_ONLY.
    DynamicArray<LostFoundPost*> browse(int viewerId, int kind, int category, bool openOnly,
                                        const std::string& text) const;
    // The best possible matches for an item (opposite kind, open, visible),
    // best first; scores in the same order.
    void findMatches(int postId, int viewerId, int limit, DynamicArray<LostFoundPost*>& matches,
                     DynamicArray<int>& scores) const;
    // The score of two items (0..100) - public so it can be tested.
    int matchScore(const LostFoundPost& first, const LostFoundPost& second) const;

    void onEvent(const InteractionEvent& event) override;

private:
    ItemInfo* findInfo(int postId) const;
    static int countSharedWords(const std::string& first, const std::string& second);

    EventHub& events;
    PostManager& posts;
    const UserManager& users;
    const VisibilityRule& visibility;
    DynamicArray<ItemInfo*> infos;
    DynamicArray<Claim*> claims;
    bool itemsChanged;
};
