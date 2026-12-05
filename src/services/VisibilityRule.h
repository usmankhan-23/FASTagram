#pragma once

#include "models/Comment.h"
#include "models/Post.h"
#include "services/GroupManager.h"
#include "services/UserManager.h"

// VisibilityRule is THE one place that decides who may see what
// (A5 private accounts, R4 block/mute/restrict, X6 private study groups).
//
// The home feed, explore grid, search, tag page, profile, chats and
// notifications all ask this class, so the rule is written once and every
// screen agrees (handbook section 7). The privacy part itself is the
// account's own method Account::showsContentTo(); this class combines it
// with the relations that only the UserManager knows.
class VisibilityRule
{
public:
    VisibilityRule(const UserManager& userManager, const GroupManager& groupManager);

    // R4: blocked people vanish from each other everywhere.
    bool canSeeAccount(int viewerId, int ownerId) const;

    // A5: may the viewer see this account's posts? (public, own, or approved follower)
    bool canSeePostsOf(int viewerId, int ownerId) const;

    // A single post: the rules above, plus study-group posts for members only,
    // and an archived post (P9) for its author only.
    bool canSeePost(int viewerId, const Post& post) const;

    // R4 mute: the post-discovery lists (Home feed, Explore, tag pages and
    // post search) also hide MUTED accounts and ARCHIVED posts (P9, even the
    // viewer's own). A profile does NOT ask this:
    // visiting it on purpose still shows the posts (and the Unmute button).
    bool showsInDiscovery(int viewerId, const Post& post) const;

    // R4 restrict: a restricted person's comments on the restricter's posts
    // are only seen by the two of them. Blocked people's comments are hidden.
    bool canSeeComment(int viewerId, const Post& post, const Comment& comment) const;

    // S1-S4 + R5: may the viewer see this account's stories and highlights?
    // The owner always; otherwise the SAME rule as the account's posts
    // (A5: a private account only for approved followers; R4: never across
    // a block). Every story and highlight screen asks only this.
    bool canSeeStoriesOf(int viewerId, int ownerId) const;

private:
    const UserManager& users;
    const GroupManager& groups;
};
