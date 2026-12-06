#include "models/Story.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Story::nextId = 1;

int Story::loadingVersion = Story::RECORD_VERSION;

void Story::setLoadingVersion(int version)
{
    loadingVersion = version;
}

int Story::getLoadingVersion()
{
    return loadingVersion;
}

// B1: the same rules as a picture story (the thumbnail is the picture),
// done by CONSTRUCTOR DELEGATION: this constructor first runs the one below.
Story::Story(int owner, const VideoClip& clip, const Time& created)
    : Story(owner, clip.getThumbnailName(), created)
{
    if (ErrorState::hasError())
    {
        return;
    }
    if (clip.isEmpty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a video for your story first.");
        return;
    }
    video = clip;
}

Story::Story(int owner, const std::string& picture, const Time& created)
    : id(0),
      ownerId(owner),
      imageName(picture),
      createdAt(created),
      expiresAt(Time(created.getSeconds() + LIFETIME_SECONDS))
{
    if (owner <= 0)
    {
        ErrorState::report(ErrorState::VALIDATION, "A story needs an owner.");
        return;
    }
    if (picture.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Pick a picture for your story first.");
        return;
    }
    if (picture.size() > 200)
    {
        ErrorState::report(ErrorState::VALIDATION, "That picture name is too long.");
        return;
    }
    // Every check passed: only now is an Id used up.
    id = nextId;
    nextId++;
}

Story::Story()
    : id(0),
      ownerId(0),
      createdAt(Time(0)),
      expiresAt(Time(0))
{
}

int Story::getId() const
{
    return id;
}

int Story::getOwnerId() const
{
    return ownerId;
}

std::string Story::getImageName() const
{
    return imageName;
}

Time Story::getCreatedAt() const
{
    return createdAt;
}

Time Story::getExpiresAt() const
{
    return expiresAt;
}

bool Story::isExpiredAt(const Time& now) const
{
    return !(now < expiresAt);   // expired once now >= expiresAt
}

std::int64_t Story::getSecondsLeft(const Time& now) const
{
    std::int64_t left = expiresAt - now;
    if (left < 0)
    {
        return 0;
    }
    return left;
}

std::string Story::getTimeLeftLabel(const Time& now) const
{
    std::int64_t left = getSecondsLeft(now);
    if (left <= 0)
    {
        return "Expired";
    }
    if (left >= Time::SECONDS_PER_HOUR)
    {
        return std::to_string(left / Time::SECONDS_PER_HOUR) + "h left";
    }
    if (left >= Time::SECONDS_PER_MINUTE)
    {
        return std::to_string(left / Time::SECONDS_PER_MINUTE) + "m left";
    }
    return "Less than a minute left";
}

bool Story::addViewer(int accountId)
{
    if (accountId <= 0 || accountId == ownerId || hasViewed(accountId))
    {
        return false;   // the owner and repeat views are not counted
    }
    viewerIds.push_back(accountId);
    return true;
}

bool Story::hasViewed(int accountId) const
{
    for (std::size_t i = 0; i < viewerIds.size(); i++)
    {
        if (viewerIds[i] == accountId)
        {
            return true;
        }
    }
    return false;
}

const DynamicArray<int>& Story::getViewerIds() const
{
    return viewerIds;
}

int Story::getViewCount() const
{
    return static_cast<int>(viewerIds.size());
}

ReactionSet::Change Story::react(int accountId, ReactionSet::Kind kind)
{
    return reactions.react(accountId, kind);
}

const ReactionSet& Story::getReactions() const
{
    return reactions;
}

void Story::removeEverythingBy(int accountId)
{
    for (std::size_t i = 0; i < viewerIds.size(); i++)
    {
        if (viewerIds[i] == accountId)
        {
            viewerIds.erase(viewerIds.begin() + i);
            break;
        }
    }
    reactions.remove(accountId);
}

// Layout: Id, owner Id, picture name, created, expires, viewer count and
// each viewer Id, then the reactions (count + pairs).
void Story::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, ownerId);
    BinaryIO::writeString(out, imageName);
    BinaryIO::writeInt64(out, createdAt.getSeconds());
    BinaryIO::writeInt64(out, expiresAt.getSeconds());
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(viewerIds.size()));
    for (std::size_t i = 0; i < viewerIds.size(); i++)
    {
        BinaryIO::writeInt32(out, viewerIds[i]);
    }
    reactions.writeTo(out);
    video.write(out);   // version 2 (B1)
}

const VideoClip& Story::getVideo() const
{
    return video;
}

bool Story::hasVideo() const
{
    return !video.isEmpty();
}

bool Story::usesFile(const std::string& fileName) const
{
    return (!fileName.empty() && fileName == imageName) || video.usesFile(fileName);
}

void Story::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    ownerId = BinaryIO::readInt32(in);
    imageName = BinaryIO::readString(in);
    createdAt = Time(BinaryIO::readInt64(in));
    expiresAt = Time(BinaryIO::readInt64(in));
    if (ErrorState::hasError())
    {
        return;
    }
    // Re-establish the invariants: a damaged file must not create a story
    // without an owner or picture, or one that lives longer than 24 hours.
    if (id <= 0 || ownerId <= 0 || imageName.empty() ||
        expiresAt - createdAt != LIFETIME_SECONDS)
    {
        ErrorState::report(ErrorState::FILE, "stories.dat: a story record is damaged.");
        return;
    }

    viewerIds.clear();
    std::int32_t viewerCount = BinaryIO::readInt32(in);
    if (viewerCount < 0 || viewerCount > MAX_VIEWERS)
    {
        ErrorState::report(ErrorState::FILE, "stories.dat: a viewer list is damaged.");
        return;
    }
    for (std::int32_t i = 0; i < viewerCount; i++)
    {
        int viewer = BinaryIO::readInt32(in);
        if (ErrorState::hasError())
        {
            return;
        }
        if (!addViewer(viewer))
        {
            ErrorState::report(ErrorState::FILE, "stories.dat: a viewer entry is damaged.");
            return;
        }
    }
    reactions.readFrom(in, "stories.dat");
    if (ErrorState::hasError())
    {
        return;
    }
    video = VideoClip();
    if (loadingVersion >= 2)
    {
        video.read(in);   // B1 (empty for a picture story)
        if (ErrorState::hasError())
        {
            return;
        }
    }
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int Story::getNextId()
{
    return nextId;
}

void Story::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
