#include "models/StoryReplyNotification.h"

StoryReplyNotification::StoryReplyNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

StoryReplyNotification::StoryReplyNotification()
    : Notification()
{
}

std::uint8_t StoryReplyNotification::getTypeTag() const
{
    return TAG_STORY_REPLY;
}

std::string StoryReplyNotification::getText() const
{
    return "replied to your story.";
}

std::string StoryReplyNotification::getIconName() const
{
    return "send";
}

void StoryReplyNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openChatWith(getActorId());
}
