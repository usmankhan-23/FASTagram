#pragma once

#include "services/FeedOrder.h"

// F4: most liked first; equal likes -> newest first.
class MostLikedOrder : public FeedOrder
{
public:
    bool operator()(const Post* first, const Post* second) const override;
    std::string getName() const override;
};
