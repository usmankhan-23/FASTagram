#pragma once

#include <cstdint>
#include <string>

#include "core/Serializable.h"
#include "core/Time.h"

// AnalyticsRecord - ONE thing that happened to a creator's content, kept
// for creator analytics: "account 4 viewed post 12 of account 1 at 14:05,
// from the feed", "account 7 liked post 12", "account 9 visited the
// profile of account 1", ...
//
// The counts on a post (likes, comments) only say HOW MANY right now; these
// records also say WHEN and BY WHOM, which is what charts per day and
// audience insights need. The records hold Ids only (never pointers), like
// every other record in the data files.
//
// PRIVACY: the records are only ever turned into totals for the owner (how
// many students, how many followers ...). No screen lists who viewed what.
class AnalyticsRecord : public Serializable
{
public:
    static const std::uint8_t TAG_RECORD = 1;   // record tag in analytics.dat

    enum Kind
    {
        VIEW = 0,           // a post was seen (feed card, post screen, reel)
        PROFILE_VISIT = 1,  // a profile was opened
        LIKE = 2,
        COMMENT = 3,        // comments and replies
        SHARE = 4,          // sent to someone in a chat
        SAVE = 5,
        FOLLOW = 6,         // ownerId gained a follower
        UNFOLLOW = 7        // ownerId lost a follower
    };
    static const int KIND_COUNT = 8;

    // Where a VIEW came from (other kinds use NO_SOURCE).
    enum Source { NO_SOURCE = 0, FEED = 1, POST_SCREEN = 2, REEL = 3, PROFILE = 4 };
    static const int SOURCE_COUNT = 5;

    // ownerId = the creator it counts for; postId = -1 for profile visits
    // and follows.
    AnalyticsRecord(Kind kind, int actorId, int ownerId, int postId, Source source, const Time& when);
    AnalyticsRecord();   // for loading

    Kind getKind() const;
    int getActorId() const;
    int getOwnerId() const;
    int getPostId() const;
    Source getSource() const;
    Time getTime() const;

    // True for likes, comments, shares and saves - the "engagement" kinds.
    bool isEngagement() const;

    static std::string getKindName(int kind);       // "Views", "Likes", ...
    static std::string getSourceName(int source);   // "Feed", "Reels", ...

    // Layout: kind (1 byte), source (1 byte), actor Id, owner Id, post Id,
    // time. A wrong kind or source is reported as a damaged file.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    Kind kind;
    int actorId;
    int ownerId;
    int postId;
    Source source;
    Time time;
};
