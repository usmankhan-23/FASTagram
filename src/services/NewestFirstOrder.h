#pragma once

#include "services/FeedOrder.h"

// F1/F4: newest posts first, using the posts' own comparison operator.
class NewestFirstOrder : public FeedOrder
{
public:
    bool operator()(const Post* first, const Post* second) const override;
    std::string getName() const override;
};
