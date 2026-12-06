#include "models/AnalyticsRecord.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

AnalyticsRecord::AnalyticsRecord(Kind recordKind, int actor, int owner, int post, Source recordSource,
                                 const Time& when)
    : kind(recordKind),
      actorId(actor),
      ownerId(owner),
      postId(post),
      source(recordSource),
      time(when)
{
}

AnalyticsRecord::AnalyticsRecord()
    : kind(VIEW),
      actorId(0),
      ownerId(0),
      postId(-1),
      source(NO_SOURCE),
      time(0)
{
}

AnalyticsRecord::Kind AnalyticsRecord::getKind() const
{
    return kind;
}

int AnalyticsRecord::getActorId() const
{
    return actorId;
}

int AnalyticsRecord::getOwnerId() const
{
    return ownerId;
}

int AnalyticsRecord::getPostId() const
{
    return postId;
}

AnalyticsRecord::Source AnalyticsRecord::getSource() const
{
    return source;
}

Time AnalyticsRecord::getTime() const
{
    return time;
}

bool AnalyticsRecord::isEngagement() const
{
    return kind == LIKE || kind == COMMENT || kind == SHARE || kind == SAVE;
}

std::string AnalyticsRecord::getKindName(int recordKind)
{
    switch (recordKind)
    {
    case VIEW:          return "Views";
    case PROFILE_VISIT: return "Profile visits";
    case LIKE:          return "Likes";
    case COMMENT:       return "Comments";
    case SHARE:         return "Shares";
    case SAVE:          return "Saves";
    case FOLLOW:        return "Follows";
    case UNFOLLOW:      return "Unfollows";
    default:            return "Other";
    }
}

std::string AnalyticsRecord::getSourceName(int recordSource)
{
    switch (recordSource)
    {
    case FEED:        return "Feed";
    case POST_SCREEN: return "Post page";
    case REEL:        return "Reels";
    case PROFILE:     return "Profile";
    default:          return "Other";
    }
}

void AnalyticsRecord::write(std::ostream& out) const
{
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(kind));
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(source));
    BinaryIO::writeInt32(out, actorId);
    BinaryIO::writeInt32(out, ownerId);
    BinaryIO::writeInt32(out, postId);
    BinaryIO::writeInt64(out, time.getSeconds());
}

void AnalyticsRecord::read(std::istream& in)
{
    std::uint8_t kindNumber = BinaryIO::readUInt8(in);
    std::uint8_t sourceNumber = BinaryIO::readUInt8(in);
    actorId = BinaryIO::readInt32(in);
    ownerId = BinaryIO::readInt32(in);
    postId = BinaryIO::readInt32(in);
    time = Time(BinaryIO::readInt64(in));
    if (ErrorState::hasError())
    {
        return;
    }
    // The constructor's rules are checked again: a record from a damaged
    // file must never become an object with an impossible kind.
    if (kindNumber >= KIND_COUNT || sourceNumber >= SOURCE_COUNT || actorId <= 0 || ownerId <= 0 ||
        postId < -1 || postId == 0)
    {
        ErrorState::report(ErrorState::FILE, "analytics.dat: an activity record is damaged.");
        return;
    }
    kind = static_cast<Kind>(kindNumber);
    source = static_cast<Source>(sourceNumber);
}
