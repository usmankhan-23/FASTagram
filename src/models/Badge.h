#pragma once

#include <string>

#include "models/PostHistory.h"

// Badge is the ABSTRACT BASE of the achievements of feature X8.
//
// Each badge DECIDES FOR ITSELF whether it is earned: isEarned() is virtual,
// so the profile simply asks every badge in a list - polymorphism, not a
// ladder of if statements.
//
// Badges are not saved: they are worked out from the account's posts
// (a PostHistory) each time, so they always agree with the posts.
//
// Family: FirstPostBadge, StreakBadge, PopularBadge.
class Badge
{
public:
    virtual ~Badge() = default;

    virtual std::string getName() const = 0;
    virtual std::string getDescription() const = 0;
    // "todayDayNumber" lets streak badges know what "today" is.
    virtual bool isEarned(const PostHistory& history, int todayDayNumber) const = 0;
};
