#include "models/FirstPostBadge.h"

std::string FirstPostBadge::getName() const
{
    return "First post";
}

std::string FirstPostBadge::getDescription() const
{
    return "Shared a first post";
}

bool FirstPostBadge::isEarned(const PostHistory& history, int todayDayNumber) const
{
    (void)todayDayNumber;
    return history.getPostCount() >= 1;
}
