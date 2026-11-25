#pragma once

#include "services/FeedOrder.h"

// F4: "following only" - newest first, and only posts by accounts the viewer
// follows (and the viewer's own posts are left out too).
class FollowingOnlyOrder : public FeedOrder
{
public:
    bool operator()(const Post* first, const Post* second) const override;
    std::string getName() const override;
    bool keeps(bool viewerFollowsAuthor, bool isOwnPost) const override;
};
