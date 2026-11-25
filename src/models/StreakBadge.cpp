#include "models/StreakBadge.h"

StreakBadge::StreakBadge(int days)
    : requiredDays(days)
{
}

std::string StreakBadge::getName() const
{
    return std::to_string(requiredDays) + "-day streak";
}

std::string StreakBadge::getDescription() const
{
    return "Posted " + std::to_string(requiredDays) + " days in a row";
}

bool StreakBadge::isEarned(const PostHistory& history, int todayDayNumber) const
{
    return history.getStreak(todayDayNumber) >= requiredDays;
}
