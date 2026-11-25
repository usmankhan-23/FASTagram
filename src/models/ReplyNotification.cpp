#include "models/ReplyNotification.h"

ReplyNotification::ReplyNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

ReplyNotification::ReplyNotification()
    : Notification()
{
}

std::uint8_t ReplyNotification::getTypeTag() const
{
    return TAG_REPLY;
}

std::string ReplyNotification::getText() const
{
    return "replied to your comment.";
}

std::string ReplyNotification::getIconName() const
{
    return "comment";
}

void ReplyNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openPost(getPostId());
}
