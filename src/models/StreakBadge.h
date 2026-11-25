#pragma once

#include "models/Badge.h"

// X8: earned while the account has posted at least "days" days in a row.
// The same class is used for several badges (3-day, 7-day) - each object
// remembers its own number of days.
class StreakBadge : public Badge
{
public:
    explicit StreakBadge(int days);

    std::string getName() const override;
    std::string getDescription() const override;
    bool isEarned(const PostHistory& history, int todayDayNumber) const override;

private:
    int requiredDays;
};
