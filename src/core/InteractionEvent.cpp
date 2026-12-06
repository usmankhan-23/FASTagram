#include "core/InteractionEvent.h"

InteractionEvent::InteractionEvent(Kind eventKind, int actor, int targetAccount, int post,
                                   const std::string& detailText)
    : kind(eventKind),
      actorId(actor),
      targetAccountId(targetAccount),
      postId(post),
      detail(detailText),
      time(Time::now())
{
}

InteractionEvent::Kind InteractionEvent::getKind() const
{
    return kind;
}

int InteractionEvent::getActorId() const
{
    return actorId;
}

int InteractionEvent::getTargetAccountId() const
{
    return targetAccountId;
}

int InteractionEvent::getPostId() const
{
    return postId;
}

std::string InteractionEvent::getDetail() const
{
    return detail;
}

Time InteractionEvent::getTime() const
{
    return time;
}

std::string InteractionEvent::getKindName() const
{
    switch (kind)
    {
    case ACCOUNT_CREATED:   return "account created";
    case LOGGED_IN:         return "logged in";
    case LOGGED_OUT:        return "logged out";
    case PROFILE_EDITED:    return "profile edited";
    case ACCOUNT_DELETED:   return "account deleted";
    case POST_CREATED:      return "post created";
    case POST_EDITED:       return "post edited";
    case POST_DELETED:      return "post deleted";
    case LIKED:             return "liked";
    case COMMENTED:         return "commented";
    case REPLIED:           return "replied";
    case COMMENT_LIKED:     return "liked a comment";
    case COMMENT_DELETED:   return "comment deleted";
    case MENTIONED:         return "mentioned";
    case VOTED:             return "voted";
    case ITEM_CLAIMED:      return "item claimed";
    case NOTICE_PUBLISHED:  return "notice published";
    case FOLLOWED:          return "followed";
    case UNFOLLOWED:        return "unfollowed";
    case FOLLOW_REQUESTED:  return "follow requested";
    case REQUEST_ACCEPTED:  return "request accepted";
    case REQUEST_DECLINED:  return "request declined";
    case BLOCKED:           return "blocked";
    case UNBLOCKED:         return "unblocked";
    case MUTED:             return "muted";
    case RESTRICTED:        return "restricted";
    case MESSAGE_SENT:      return "message sent";
    case GROUP_JOINED:      return "joined group";
    case GROUP_LEFT:        return "left group";
    case THEME_CHANGED:     return "theme changed";
    case PROFILE_EXPORTED:  return "profile exported";
    case STORY_POSTED:      return "story posted";
    case STORY_DELETED:     return "story deleted";
    case STORY_REACTED:     return "reacted to a story";
    case STORY_REPLIED:     return "replied to a story";
    case HIGHLIGHT_CHANGED: return "highlight changed";
    case MESSAGE_REACTED:   return "reacted to a message";
    case MESSAGE_UNSENT:    return "message unsent";
    case MESSAGE_REQUESTED: return "message request sent";
    case MESSAGE_REQUEST_ACCEPTED: return "message request accepted";
    case MESSAGE_REQUEST_DECLINED: return "message request declined";
    case POST_SHARED:       return "post shared";
    case POST_SAVED:        return "post saved";
    case POST_UNSAVED:      return "post unsaved";
    case COLLECTION_CHANGED: return "collection changed";
    case EVENT_JOINED:      return "joined an event";
    case EVENT_LEFT:        return "left an event";
    case EVENT_UPDATED:     return "event updated";
    case EVENT_CHECKED_IN:  return "checked in to an event";
    case LISTING_CREATED:   return "listing created";
    case LISTING_INTEREST:  return "interested in a listing";
    case LISTING_STATUS_CHANGED: return "listing status changed";
    case ROOM_JOINED:       return "joined a study room";
    case ROOM_LEFT:         return "left a study room";
    case STUDY_SESSION_ADDED: return "study session planned";
    case CLAIM_REQUESTED:   return "claim requested";
    case CLAIM_RESOLVED:    return "claim resolved";
    case POST_REPORTED:     return "post reported";
    case POST_MODERATED:    return "post moderated";
    case VIDEO_WATCHED:     return "video watched";
    }
    return "unknown";
}

std::ostream& operator<<(std::ostream& out, const InteractionEvent& event)
{
    out << event.getTime().toDateTimeText() << " | " << event.getKindName()
        << " | actor " << event.getActorId();
    if (event.getTargetAccountId() != -1)
    {
        out << " | account " << event.getTargetAccountId();
    }
    if (event.getPostId() != -1)
    {
        out << " | post " << event.getPostId();
    }
    if (!event.getDetail().empty())
    {
        // Keep the log to one line per event: newlines become spaces.
        std::string detail = event.getDetail();
        for (std::size_t i = 0; i < detail.size(); i++)
        {
            if (detail[i] == '\n' || detail[i] == '\r')
            {
                detail[i] = ' ';
            }
        }
        out << " | " << detail;
    }
    return out;
}
