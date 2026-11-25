#pragma once

#include "models/Badge.h"

// X8: earned when the account's posts have received at least "likes" likes.
class PopularBadge : public Badge
{
public:
    explicit PopularBadge(int likes);

    std::string getName() const override;
    std::string getDescription() const override;
    bool isEarned(const PostHistory& history, int todayDayNumber) const override;

private:
    int requiredLikes;
};
