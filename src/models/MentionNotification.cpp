#include "models/MentionNotification.h"

MentionNotification::MentionNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

MentionNotification::MentionNotification()
    : Notification()
{
}

std::uint8_t MentionNotification::getTypeTag() const
{
    return TAG_MENTION;
}

std::string MentionNotification::getText() const
{
    return "mentioned you.";
}

std::string MentionNotification::getIconName() const
{
    return "comment";
}

void MentionNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openPost(getPostId());
}
