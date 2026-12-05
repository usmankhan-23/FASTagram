#include "services/VisibilityRule.h"

VisibilityRule::VisibilityRule(const UserManager& userManager, const GroupManager& groupManager)
    : users(userManager),
      groups(groupManager)
{
}

bool VisibilityRule::canSeeAccount(int viewerId, int ownerId) const
{
    if (users.findAccount(ownerId) == nullptr)
    {
        return false;
    }
    return !users.isBlockedEitherWay(viewerId, ownerId);
}

bool VisibilityRule::canSeePostsOf(int viewerId, int ownerId) const
{
    if (!canSeeAccount(viewerId, ownerId))
    {
        return false;
    }
    Account* owner = users.findAccount(ownerId);
    // The account's own method decides (A5).
    return owner->showsContentTo(viewerId, users.isFollowing(viewerId, ownerId));
}

bool VisibilityRule::canSeeStoriesOf(int viewerId, int ownerId) const
{
    if (viewerId == ownerId)
    {
        return users.findAccount(ownerId) != nullptr;
    }
    return canSeePostsOf(viewerId, ownerId);
}

bool VisibilityRule::canSeePost(int viewerId, const Post& post) const
{
    if (!canSeeAccount(viewerId, post.getAuthorId()))
    {
        return false;
    }

    // P9: an archived post is only for its author (the Archived view).
    if (post.isArchived() && viewerId != post.getAuthorId())
    {
        return false;
    }

    // Study-group posts (X6): members only.
    if (post.getGroupId() != Post::NO_GROUP)
    {
        Group* group = groups.findGroup(post.getGroupId());
        return group != nullptr && group->isMember(viewerId);
    }

    // Notices are for the whole campus (X2).
    if (post.isPinned())
    {
        return true;
    }
    return canSeePostsOf(viewerId, post.getAuthorId());
}

bool VisibilityRule::showsInDiscovery(int viewerId, const Post& post) const
{
    if (!canSeePost(viewerId, post) || post.isArchived())   // P9: archived posts are never discovered
    {
        return false;
    }
    return !users.hasMuted(viewerId, post.getAuthorId());
}

bool VisibilityRule::canSeeComment(int viewerId, const Post& post, const Comment& comment) const
{
    int commenter = comment.getAuthorId();
    if (users.isBlockedEitherWay(viewerId, commenter))
    {
        return false;
    }
    if (users.hasRestricted(post.getAuthorId(), commenter))
    {
        return viewerId == commenter || viewerId == post.getAuthorId();
    }
    return true;
}
