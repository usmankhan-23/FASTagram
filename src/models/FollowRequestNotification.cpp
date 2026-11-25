#include "models/FollowRequestNotification.h"

FollowRequestNotification::FollowRequestNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

FollowRequestNotification::FollowRequestNotification()
    : Notification()
{
}

std::uint8_t FollowRequestNotification::getTypeTag() const
{
    return TAG_FOLLOW_REQUEST;
}

std::string FollowRequestNotification::getText() const
{
    return "asked to follow you.";
}

std::string FollowRequestNotification::getIconName() const
{
    return "user";
}

void FollowRequestNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openFollowRequests();
}
