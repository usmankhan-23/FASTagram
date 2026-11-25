#include "models/NoticeNotification.h"

NoticeNotification::NoticeNotification(int recipientId, int actorId, int postId)
    : Notification(recipientId, actorId, postId)
{
}

NoticeNotification::NoticeNotification()
    : Notification()
{
}

std::uint8_t NoticeNotification::getTypeTag() const
{
    return TAG_NOTICE;
}

std::string NoticeNotification::getText() const
{
    return "posted a new campus notice.";
}

std::string NoticeNotification::getIconName() const
{
    return "megaphone";
}

void NoticeNotification::onClick(NotificationNavigator& navigator) const
{
    navigator.openPost(getPostId());
}
