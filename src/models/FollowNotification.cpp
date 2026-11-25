#include "models/FollowNotification.h"

FollowNotification::FollowNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

FollowNotification::FollowNotification()
    : Notification()
{
}

std::uint8_t FollowNotification::getTypeTag() const
{
    return TAG_FOLLOW;
}

std::string FollowNotification::getText() const
{
    return "started following you.";
}

std::string FollowNotification::getIconName() const
{
    return "user";
}

void FollowNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openProfile(getActorId());
}
