#include "models/RequestAcceptedNotification.h"

RequestAcceptedNotification::RequestAcceptedNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

RequestAcceptedNotification::RequestAcceptedNotification()
    : Notification()
{
}

std::uint8_t RequestAcceptedNotification::getTypeTag() const
{
    return TAG_REQUEST_ACCEPTED;
}

std::string RequestAcceptedNotification::getText() const
{
    return "accepted your follow request.";
}

std::string RequestAcceptedNotification::getIconName() const
{
    return "check";
}

void RequestAcceptedNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openProfile(getActorId());
}
