#include "models/CommentNotification.h"

CommentNotification::CommentNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

CommentNotification::CommentNotification()
    : Notification()
{
}

std::uint8_t CommentNotification::getTypeTag() const
{
    return TAG_COMMENT;
}

std::string CommentNotification::getText() const
{
    return "commented on your post.";
}

std::string CommentNotification::getIconName() const
{
    return "comment";
}

void CommentNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openPost(getPostId());
}
