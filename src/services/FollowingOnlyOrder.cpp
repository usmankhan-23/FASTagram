#include "services/FollowingOnlyOrder.h"

bool FollowingOnlyOrder::operator()(const Post* first, const Post* second) const
{
    return *second < *first;
}

std::string FollowingOnlyOrder::getName() const
{
    return "Following";
}

bool FollowingOnlyOrder::keeps(bool viewerFollowsAuthor, bool isOwnPost) const
{
    return viewerFollowsAuthor && !isOwnPost;
}
