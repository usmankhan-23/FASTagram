#pragma once

#include "core/DynamicArray.h"

#include "models/Badge.h"
#include "services/PostManager.h"

// BadgeManager keeps the list of achievements (X8) and answers which ones
// an account has earned and how long its streak is.
//
// OWNERSHIP: the Badge objects are created with "new" in the constructor
// and deleted in the destructor. Copying is not allowed.
//
// Nothing is stored: everything is worked out from the PostManager's posts
// (through a PostHistory), so badges can never disagree with the posts.
class BadgeManager
{
public:
    explicit BadgeManager(const PostManager& postManager);
    ~BadgeManager();

    BadgeManager(const BadgeManager&) = delete;
    BadgeManager& operator=(const BadgeManager&) = delete;

    const DynamicArray<Badge*>& getAllBadges() const;
    DynamicArray<const Badge*> getEarnedBadges(int accountId) const;
    int getStreak(int accountId) const;

private:
    const PostManager& posts;
    DynamicArray<Badge*> badges;
};
