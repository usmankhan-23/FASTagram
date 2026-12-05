#include "models/MessageReactionNotification.h"

MessageReactionNotification::MessageReactionNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

MessageReactionNotification::MessageReactionNotification()
    : Notification()
{
}

std::uint8_t MessageReactionNotification::getTypeTag() const
{
    return TAG_MESSAGE_REACTION;
}

std::string MessageReactionNotification::getText() const
{
    return "reacted to your message.";
}

std::string MessageReactionNotification::getIconName() const
{
    return "heart";
}

void MessageReactionNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openChatWith(getActorId());
}
