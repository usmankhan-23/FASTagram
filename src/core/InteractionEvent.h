#pragma once

#include <ostream>
#include <string>

#include "core/Time.h"

// InteractionEvent describes ONE thing that happened in the app:
// "account 3 liked post 12", "account 5 followed account 2", ...
//
// The manager that did the work (PostManager, UserManager, ...) creates an
// event and gives it to the EventHub, which passes it to every listener
// (see InteractionListener). The NotificationManager turns some events into
// notifications (N1) and the ActivityLog writes every event to
// activity.log (N3). Thanks to this, the managers never include each other
// just to say "something happened" - the LISTENER ARRANGEMENT the handbook
// asks for (section 7).
//
// It only holds numbers (Ids) and a little text, so it lives in the core layer.
class InteractionEvent
{
public:
    enum Kind
    {
        ACCOUNT_CREATED,
        LOGGED_IN,
        LOGGED_OUT,
        PROFILE_EDITED,
        ACCOUNT_DELETED,
        POST_CREATED,
        POST_EDITED,
        POST_DELETED,
        LIKED,
        COMMENTED,
        REPLIED,
        COMMENT_LIKED,
        COMMENT_DELETED,
        MENTIONED,
        VOTED,
        ITEM_CLAIMED,
        NOTICE_PUBLISHED,
        FOLLOWED,
        UNFOLLOWED,
        FOLLOW_REQUESTED,
        REQUEST_ACCEPTED,
        REQUEST_DECLINED,
        BLOCKED,
        UNBLOCKED,
        MUTED,
        RESTRICTED,
        MESSAGE_SENT,
        GROUP_JOINED,
        GROUP_LEFT,
        THEME_CHANGED,
        PROFILE_EXPORTED
    };

    // actorId          : the account that did it (-1 if nobody)
    // targetAccountId  : the account it was done to, e.g. the post's author (-1 if none)
    // postId           : the post it is about (-1 if none)
    // detail           : a little extra text for the log, e.g. the comment text
    InteractionEvent(Kind kind, int actorId, int targetAccountId, int postId,
                     const std::string& detail);

    Kind getKind() const;
    int getActorId() const;
    int getTargetAccountId() const;
    int getPostId() const;
    std::string getDetail() const;
    Time getTime() const;

    // Short name of the kind, e.g. "liked" (used in activity.log).
    std::string getKindName() const;

private:
    Kind kind;
    int actorId;
    int targetAccountId;
    int postId;
    std::string detail;
    Time time;
};

// STREAM INSERTION (a non-member operator): writes the event as one line
// of text, e.g.  "25 Nov 2026 14:05 | liked | actor 3 | account 1 | post 12 | ..."
// so the activity log can simply do:  file << event << "\n";
std::ostream& operator<<(std::ostream& out, const InteractionEvent& event);
