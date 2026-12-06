#include "services/NotificationFactory.h"

#include "core/ErrorState.h"
#include "models/CampusNotification.h"
#include "models/CommentLikeNotification.h"
#include "models/CommentNotification.h"
#include "models/FollowNotification.h"
#include "models/FollowRequestNotification.h"
#include "models/LikeNotification.h"
#include "models/MentionNotification.h"
#include "models/MessageReactionNotification.h"
#include "models/MessageRequestNotification.h"
#include "models/NoticeNotification.h"
#include "models/ReplyNotification.h"
#include "models/RequestAcceptedNotification.h"
#include "models/StoryReactionNotification.h"
#include "models/StoryReplyNotification.h"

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
    case InteractionEvent::STORY_REACTED:    return new StoryReactionNotification(recipientId, actor, -1);
    case InteractionEvent::STORY_REPLIED:    return new StoryReplyNotification(recipientId, actor, -1);
    case InteractionEvent::MESSAGE_REACTED:  return new MessageReactionNotification(recipientId, actor, -1);
    case InteractionEvent::MESSAGE_REQUESTED: return new MessageRequestNotification(recipientId, actor, -1);
    // Campus features: the sentence is made here from the event's detail.
    case InteractionEvent::EVENT_JOINED:
        return new CampusNotification(recipientId, actor, post, CampusNotification::EVENT,
                                      "is going to your event \"" + event.getDetail() + "\".");
    case InteractionEvent::EVENT_UPDATED:
        return new CampusNotification(recipientId, actor, post, CampusNotification::EVENT, event.getDetail() + ".");
    case InteractionEvent::LISTING_INTEREST:
        return new CampusNotification(recipientId, actor, -1, CampusNotification::MARKET,
                                      "is interested in your listing \"" + event.getDetail() + "\".");
    case InteractionEvent::LISTING_STATUS_CHANGED:
        return new CampusNotification(recipientId, actor, -1, CampusNotification::MARKET, event.getDetail() + ".");
    case InteractionEvent::ROOM_JOINED:
        return new CampusNotification(recipientId, actor, -1, CampusNotification::STUDY_ROOM,
                                      "joined your study room (" + event.getDetail() + ").");
    case InteractionEvent::STUDY_SESSION_ADDED:
        return new CampusNotification(recipientId, actor, -1, CampusNotification::STUDY_ROOM,
                                      "planned a study session: " + event.getDetail() + ".");
    case InteractionEvent::CLAIM_REQUESTED:
        return new CampusNotification(recipientId, actor, post, CampusNotification::LOST_FOUND,
                                      "claimed your lost-and-found report \"" + event.getDetail() + "\". Check it and accept or reject.");
    case InteractionEvent::CLAIM_RESOLVED:
        return new CampusNotification(recipientId, actor, post, CampusNotification::LOST_FOUND,
                                      event.getDetail() == "accepted" ? "accepted your claim. Arrange the hand-over in a chat."
                                                                      : "did not accept your claim.");
    case InteractionEvent::POST_MODERATED:
        return new CampusNotification(recipientId, actor, post, CampusNotification::MODERATION, event.getDetail());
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
    case Notification::TAG_STORY_REACTION:   return new StoryReactionNotification();
    case Notification::TAG_STORY_REPLY:      return new StoryReplyNotification();
    case Notification::TAG_MESSAGE_REACTION: return new MessageReactionNotification();
    case Notification::TAG_MESSAGE_REQUEST:  return new MessageRequestNotification();
    case Notification::TAG_CAMPUS:           return new CampusNotification();
    }
    ErrorState::report(ErrorState::FILE, "notifications.dat: unknown notification tag " + std::to_string(typeTag) + ".");
    return nullptr;
}
