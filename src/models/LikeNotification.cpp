#include "models/LikeNotification.h"

LikeNotification::LikeNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

LikeNotification::LikeNotification()
    : Notification()
{
}

std::uint8_t LikeNotification::getTypeTag() const
{
    return TAG_LIKE;
}

std::string LikeNotification::getText() const
{
    return "liked your post.";
}

std::string LikeNotification::getIconName() const
{
    return "heart";
}

void LikeNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openPost(getPostId());
}
