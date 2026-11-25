#include "models/PopularBadge.h"

PopularBadge::PopularBadge(int likes)
    : requiredLikes(likes)
{
}

std::string PopularBadge::getName() const
{
    return "Popular";
}

std::string PopularBadge::getDescription() const
{
    return std::to_string(requiredLikes) + " likes received";
}

bool PopularBadge::isEarned(const PostHistory& history, int todayDayNumber) const
{
    (void)todayDayNumber;
    return history.getLikeCount() >= requiredLikes;
}
