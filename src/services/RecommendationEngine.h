#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "core/Time.h"
#include "services/AnalyticsManager.h"
#include "services/EventManager.h"
#include "services/InterestProfile.h"
#include "services/MarketplaceManager.h"
#include "services/PostManager.h"
#include "services/Recommendation.h"
#include "services/SavedManager.h"
#include "services/StudyRoomManager.h"
#include "services/UserManager.h"
#include "services/VisibilityRule.h"

// RecommendationEngine - the "For you" suggestions: posts, people, events,
// marketplace listings and study rooms, each with the reason it was picked.
//
// HOW IT DECIDES (all from data on this computer):
//   1. buildProfile() collects what the person really did (InterestProfile):
//      hashtags of posts they saved (4), liked or commented on (3), wrote
//      (2) or viewed (1); creators they engage with; categories of events
//      they joined and listings they asked about; their study-room courses.
//   2. Each candidate gets POINTS per signal (below). Only candidates with
//      at least one real signal are suggested, best first, and the reason
//      names the strongest signal.
//
//   Posts   : matching hashtags, liked by people you follow, a creator you
//             engage with, popularity, newness. Already liked / saved /
//             own posts are left out; posts you already viewed count less.
//   People  : followed by people you follow, they follow you, in the same
//             study room, they engage with your posts, you engage with
//             theirs, they post about what you like.
//   Events  : like the events you joined, people you follow are going, an
//             organiser you follow, matching words, happening soon.
//   Listings: like the listings you asked about, matching words (courses,
//             hashtags), a seller you follow.
//   Rooms   : people you follow are members, matching course / subject,
//             a study session coming up.
//
// RULES IT NEVER BREAKS: nothing the person may not see (the one
// VisibilityRule: blocked, private, muted), nothing of their own, nothing
// they already joined / follow / asked about, and no anonymous posts (so
// no hint about who wrote them).
//
// It only READS the managers (const references) and keeps nothing, so it
// needs no file.
class RecommendationEngine
{
public:
    RecommendationEngine(const PostManager& postManager, const UserManager& userManager,
                         const VisibilityRule& visibilityRule, const SavedManager& savedManager,
                         const EventManager& eventManager, const MarketplaceManager& marketplaceManager,
                         const StudyRoomManager& roomManager, const AnalyticsManager& analyticsManager);

    InterestProfile buildProfile(int viewerId) const;

    DynamicArray<Recommendation> recommendPosts(int viewerId, int maxCount, const Time& now) const;
    DynamicArray<Recommendation> recommendPeople(int viewerId, int maxCount) const;
    DynamicArray<Recommendation> recommendEvents(int viewerId, int maxCount, const Time& now) const;
    DynamicArray<Recommendation> recommendListings(int viewerId, int maxCount, const Time& now) const;
    DynamicArray<Recommendation> recommendRooms(int viewerId, int maxCount, const Time& now) const;

private:
    void addPostInterests(int viewerId, InterestProfile& profile) const;
    void addCampusInterests(int viewerId, InterestProfile& profile) const;
    bool isRecommendablePost(int viewerId, const Post& post) const;
    std::string nameOf(int accountId) const;
    // "Sara" / "Sara and 2 others" from a list of Ids (the first one named).
    std::string namesText(const DynamicArray<int>& accountIds) const;

    const PostManager& posts;
    const UserManager& users;
    const VisibilityRule& visibility;
    const SavedManager& saved;
    const EventManager& campusEvents;
    const MarketplaceManager& market;
    const StudyRoomManager& rooms;
    const AnalyticsManager& analytics;
};
