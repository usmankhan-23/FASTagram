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
    // ANONYMOUS posts are not linked to the author's account in any way, so
    // the author's privacy, blocks and mutes are NOT asked (otherwise blocking
    // someone and watching a post disappear would reveal who wrote it).
    // Safety comes from reporting and moderation instead: a post hidden for
    // review is seen only by its author and by admins.
    if (post.isAnonymous())
    {
        Account* viewer = users.findAccount(viewerId);
        if (viewer == nullptr || users.findAccount(post.getAuthorId()) == nullptr)
        {
            return false;
        }
        if (post.isHiddenByModeration())
        {
            return viewerId == post.getAuthorId() || viewer->canDeleteAnyPost();
        }
        return true;
    }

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
    // P9: archived posts are never discovered; anonymous posts live only on
    // the Anonymous board (not in feeds, Explore, tags or search).
    if (!canSeePost(viewerId, post) || post.isArchived() || post.isAnonymous())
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
