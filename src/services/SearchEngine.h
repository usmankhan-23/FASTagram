#pragma once

#include <string>
#include "core/DynamicArray.h"
#include "core/SortedMap.h"

#include "core/SearchHistory.h"

#include "models/Account.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "services/VisibilityRule.h"

// SearchEngine is the ONE class with the search rules (features Q1, Q2).
// Screens only ask it and show the answers; no screen has its own matching.
//
// Q1 find people: by display name, username, or roll number. A roll number
//    is compared with RollNumber's own operator== (so "I26-1234" finds
//    "i26-1234"). Blocked accounts never appear (R4).
// Q2 find posts and tags: captions are searched; tags use the same text
//    parser as P6 and the tag index from tags.txt.
// Q3 recent searches: one bounded SearchHistory per account, in memory for
//    this run only (no file).
// Q4 suggested people: people followed by the people you follow. The
//    algorithm lives here, not in a screen.
class SearchEngine
{
public:
    SearchEngine(const UserManager& userManager, const PostManager& postManager,
                 const VisibilityRule& visibilityRule);

    DynamicArray<Account*> findPeople(const std::string& query, int viewerId) const;
    DynamicArray<Post*> findPosts(const std::string& query, int viewerId) const;
    DynamicArray<std::string> findTags(const std::string& query, int viewerId) const;   // Q2, viewer-aware

    // Q1: does this account match the query? (also used by the people lists, R3)
    bool matchesPerson(const Account& account, const std::string& query) const;

    // Q3: recent searches of one account (newest first).
    void rememberSearch(int accountId, const std::string& query);
    const DynamicArray<std::string>& getRecentSearches(int accountId) const;
    void removeRecentSearch(int accountId, int index);
    void clearRecentSearches(int accountId);

    // Q4: up to maxCount account Ids, best first. A candidate is followed by
    // people the viewer follows; the viewer, accounts the viewer already
    // follows or has asked to follow, deleted accounts and accounts blocked
    // either way are left out. Ranked by how many of the viewer's followings
    // follow them; equal counts: the smaller account Id first.
    DynamicArray<int> suggestPeople(int viewerId, int maxCount) const;

    // Q4: how many accounts the viewer follows also follow this account.
    int countFollowedByFollowings(int viewerId, int accountId) const;

private:
    const UserManager& users;
    const PostManager& posts;
    const VisibilityRule& visibility;
    SortedMap<int, SearchHistory> histories;   // Q3: account Id -> its recent searches
};
