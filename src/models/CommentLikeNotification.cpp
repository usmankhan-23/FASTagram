#include "models/CommentLikeNotification.h"

CommentLikeNotification::CommentLikeNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

CommentLikeNotification::CommentLikeNotification()
    : Notification()
{
}

std::uint8_t CommentLikeNotification::getTypeTag() const
{
    return TAG_COMMENT_LIKE;
}

std::string CommentLikeNotification::getText() const
{
    return "liked your comment.";
}

std::string CommentLikeNotification::getIconName() const
{
    return "heart";
}

void CommentLikeNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openPost(getPostId());
}
