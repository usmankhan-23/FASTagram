#include "models/MessageRequestNotification.h"

MessageRequestNotification::MessageRequestNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

MessageRequestNotification::MessageRequestNotification()
    : Notification()
{
}

std::uint8_t MessageRequestNotification::getTypeTag() const
{
    return TAG_MESSAGE_REQUEST;
}

std::string MessageRequestNotification::getText() const
{
    return "sent you a message request.";
}

std::string MessageRequestNotification::getIconName() const
{
    return "send";
}

void MessageRequestNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openMessageRequests();
}
