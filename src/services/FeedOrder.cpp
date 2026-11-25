#include "services/FeedOrder.h"

bool FeedOrder::keeps(bool viewerFollowsAuthor, bool isOwnPost) const
{
    (void)viewerFollowsAuthor;
    (void)isOwnPost;
    return true;
}
