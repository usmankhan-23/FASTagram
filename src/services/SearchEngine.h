#pragma once

#include <string>
#include <vector>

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
class SearchEngine
{
public:
    SearchEngine(const UserManager& userManager, const PostManager& postManager,
                 const VisibilityRule& visibilityRule);

    std::vector<Account*> findPeople(const std::string& query, int viewerId) const;
    std::vector<Post*> findPosts(const std::string& query, int viewerId) const;
    std::vector<std::string> findTags(const std::string& query) const;

    // Q1: does this account match the query? (also used by the people lists, R3)
    bool matchesPerson(const Account& account, const std::string& query) const;

private:
    const UserManager& users;
    const PostManager& posts;
    const VisibilityRule& visibility;
};
