#include "models/StoryReactionNotification.h"

StoryReactionNotification::StoryReactionNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

StoryReactionNotification::StoryReactionNotification()
    : Notification()
{
}

std::uint8_t StoryReactionNotification::getTypeTag() const
{
    return TAG_STORY_REACTION;
}

std::string StoryReactionNotification::getText() const
{
    return "reacted to your story.";
}

std::string StoryReactionNotification::getIconName() const
{
    return "heart";
}

void StoryReactionNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openYourStories();
}
