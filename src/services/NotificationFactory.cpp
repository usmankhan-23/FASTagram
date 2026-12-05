#include "services/NotificationFactory.h"

#include "core/ErrorState.h"
#include "models/CommentLikeNotification.h"
#include "models/CommentNotification.h"
#include "models/FollowNotification.h"
#include "models/FollowRequestNotification.h"
#include "models/LikeNotification.h"
#include "models/MentionNotification.h"
#include "models/NoticeNotification.h"
#include "models/ReplyNotification.h"
#include "models/RequestAcceptedNotification.h"

Notification* NotificationFactory::createForEvent(const InteractionEvent& event, int recipientId)
{
    int actor = event.getActorId();
    int post = event.getPostId();
    switch (event.getKind())
    {
    case InteractionEvent::LIKED:            return new LikeNotification(recipientId, actor, post);
    case InteractionEvent::COMMENT_LIKED:    return new CommentLikeNotification(recipientId, actor, post);
    case InteractionEvent::COMMENTED:        return new CommentNotification(recipientId, actor, post);
    case InteractionEvent::REPLIED:          return new ReplyNotification(recipientId, actor, post);
    case InteractionEvent::MENTIONED:        return new MentionNotification(recipientId, actor, post);
    case InteractionEvent::FOLLOWED:         return new FollowNotification(recipientId, actor, -1);
    case InteractionEvent::FOLLOW_REQUESTED: return new FollowRequestNotification(recipientId, actor, -1);
    case InteractionEvent::REQUEST_ACCEPTED: return new RequestAcceptedNotification(recipientId, actor, -1);
    case InteractionEvent::NOTICE_PUBLISHED: return new NoticeNotification(recipientId, actor, post);
    default:
        return nullptr;   // this event does not make a notification
    }
}

Notification* NotificationFactory::createEmpty(std::uint8_t typeTag)
{
    switch (typeTag)
    {
    case Notification::TAG_LIKE:             return new LikeNotification();
    case Notification::TAG_COMMENT_LIKE:     return new CommentLikeNotification();
    case Notification::TAG_COMMENT:          return new CommentNotification();
    case Notification::TAG_REPLY:            return new ReplyNotification();
    case Notification::TAG_MENTION:          return new MentionNotification();
    case Notification::TAG_FOLLOW:           return new FollowNotification();
    case Notification::TAG_FOLLOW_REQUEST:   return new FollowRequestNotification();
    case Notification::TAG_REQUEST_ACCEPTED: return new RequestAcceptedNotification();
    case Notification::TAG_NOTICE:           return new NoticeNotification();
    }
    ErrorState::report(ErrorState::FILE, "notifications.dat: unknown notification tag " + std::to_string(typeTag) + ".");
    return nullptr;
}
