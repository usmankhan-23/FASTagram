#pragma once

#include "models/Badge.h"

// X8: earned with the very first post.
class FirstPostBadge : public Badge
{
public:
    std::string getName() const override;
    std::string getDescription() const override;
    bool isEarned(const PostHistory& history, int todayDayNumber) const override;
};
