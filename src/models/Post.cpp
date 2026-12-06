#include "models/Post.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Post::nextId = 1;
int Post::loadingVersion = Post::RECORD_VERSION;

Post::Post(int author, int group, const std::string& text)
    : id(0),
      authorId(author),
      groupId(group),
      createdAt(Time::now()),
      archived(false),
      pinnedToProfile(false)
{
    setCaption(text);   // validated
    // The Id is NOT taken here: the derived class still has its own checks.
    // Each derived constructor calls takeNextId() as its last step, so only
    // a post that passed every check uses up an Id.
}

void Post::takeNextId()
{
    id = nextId;
    nextId++;
}

Post::Post()
    : id(0),
      authorId(0),
      groupId(NO_GROUP),
      createdAt(Time::now()),
      archived(false),
      pinnedToProfile(false)
{
}

Post::~Post()
{
    // COMPOSITION: the post owns its comments.
    for (std::size_t i = 0; i < comments.size(); i++)
    {
        delete comments[i];
    }
}

// ---------------------------------------------------------------------------
// Defaults for the optional virtual functions
// ---------------------------------------------------------------------------

bool Post::isAnonymous() const
{
    return false;   // normal posts show their author
}

bool Post::isHiddenByModeration() const
{
    return false;   // only anonymous posts are hidden automatically
}

const VideoClip* Post::getVideo() const
{
    return nullptr;
}

bool Post::isPinned() const
{
    return false;
}

DynamicArray<std::string> Post::getImageNames() const
{
    return DynamicArray<std::string>();   // no pictures
}

std::string Post::getSearchText() const
{
    return caption;
}

std::string Post::getShortText() const
{
    std::string text = getKindName() + " post";
    if (!caption.empty())
    {
        text += ": " + caption;
    }
    return text;
}

// ---------------------------------------------------------------------------
// Data
// ---------------------------------------------------------------------------

int Post::getId() const
{
    return id;
}

int Post::getAuthorId() const
{
    return authorId;
}

int Post::getGroupId() const
{
    return groupId;
}

std::string Post::getCaption() const
{
    return caption;
}

Time Post::getCreatedAt() const
{
    return createdAt;
}

void Post::setCreatedAt(const Time& time)
{
    createdAt = time;
}

void Post::checkTextLength(const std::string& text, int maxLength, const std::string& what)
{
    if (static_cast<int>(text.size()) > maxLength)
    {
        ErrorState::report(ErrorState::VALIDATION, what + " is at most " + std::to_string(maxLength) + " characters.");
        return;
    }
}

void Post::setCaption(const std::string& newCaption)
{
    checkTextLength(newCaption, MAX_CAPTION_LENGTH, "The caption");
    if (ErrorState::hasError())
    {
        return;   // too long: the caption stays as it was
    }
    caption = newCaption;
}

bool Post::canBeEditedBy(const Account& account) const
{
    return account.getId() == authorId;
}

bool Post::canBeDeletedBy(const Account& account) const
{
    return account.getId() == authorId || account.canDeleteAnyPost();
}

// ---------------------------------------------------------------------------
// Comments
// ---------------------------------------------------------------------------

void Post::addComment(Comment* comment)
{
    comments.push_back(comment);
}

const DynamicArray<Comment*>& Post::getComments() const
{
    return comments;
}

Comment* Post::findComment(int commentId)
{
    for (std::size_t i = 0; i < comments.size(); i++)
    {
        Comment* found = comments[i]->findInTree(commentId);
        if (found != nullptr)
        {
            return found;
        }
    }
    return nullptr;
}

bool Post::deleteComment(int commentId)
{
    for (std::size_t i = 0; i < comments.size(); i++)
    {
        if (comments[i]->getId() == commentId)
        {
            delete comments[i];
            comments.erase(comments.begin() + i);
            return true;
        }
        if (comments[i]->deleteReply(commentId))
        {
            return true;
        }
    }
    return false;
}

int Post::countComments() const
{
    int count = 0;
    for (std::size_t i = 0; i < comments.size(); i++)
    {
        count += 1 + comments[i]->countAllReplies();
    }
    return count;
}

void Post::removeEverythingBy(int accountId)
{
    removeLike(accountId);
    for (std::size_t i = 0; i < comments.size();)
    {
        if (comments[i]->getAuthorId() == accountId)
        {
            delete comments[i];
            comments.erase(comments.begin() + i);
        }
        else
        {
            comments[i]->removeEverythingBy(accountId);
            i++;
        }
    }
}

bool Post::vote(int accountId, int option)
{
    (void)accountId;
    (void)option;
    return false;   // only polls can be voted on
}

bool Post::claim(int accountId)
{
    (void)accountId;
    return false;   // only lost-and-found items can be claimed
}

bool Post::operator<(const Post& other) const
{
    if (createdAt != other.createdAt)
    {
        return createdAt < other.createdAt;   // Time's own operator<
    }
    return id < other.id;
}

// ---------------------------------------------------------------------------
// Serializable. Base layout: Id, author Id, group Id, time, caption, likes.
// Comments are saved in comments.dat, not here.
// ---------------------------------------------------------------------------

void Post::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, authorId);
    BinaryIO::writeInt32(out, groupId);
    BinaryIO::writeInt64(out, createdAt.getSeconds());
    BinaryIO::writeString(out, caption);
    writeLikes(out);
    // Version 2 (P9): one byte each, 0 or 1 (a bool converts to 0 or 1).
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(archived));
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(pinnedToProfile));
}

void Post::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    authorId = BinaryIO::readInt32(in);
    groupId = BinaryIO::readInt32(in);
    createdAt = Time(BinaryIO::readInt64(in));
    std::string loadedCaption = BinaryIO::readString(in);
    readLikes(in);

    // P9: a version-1 record has no states (the post was never archived or
    // pinned); a version-2 record has two bytes that must be 0 or 1.
    archived = false;
    pinnedToProfile = false;
    if (loadingVersion >= 2)
    {
        std::uint8_t archivedByte = BinaryIO::readUInt8(in);
        std::uint8_t pinnedByte = BinaryIO::readUInt8(in);
        if (archivedByte > 1 || pinnedByte > 1 || (archivedByte == 1 && pinnedByte == 1))
        {
            ErrorState::report(ErrorState::FILE, "posts.dat: a post has damaged archive/pin states.");
            return;
        }
        archived = archivedByte == 1;
        pinnedToProfile = pinnedByte == 1;
    }

    if (id <= 0 || authorId <= 0 || static_cast<int>(loadedCaption.size()) > MAX_CAPTION_LENGTH)
    {
        ErrorState::report(ErrorState::FILE, "posts.dat: a post record is damaged.");
        return;
    }
    caption = loadedCaption;
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

// ---------------------------------------------------------------------------
// P9: archive and pin to the profile (defined steps only)
// ---------------------------------------------------------------------------

bool Post::isArchived() const
{
    return archived;
}

bool Post::isPinnedToProfile() const
{
    return pinnedToProfile;
}

void Post::archive()
{
    archived = true;
    pinnedToProfile = false;   // a hidden post cannot stay pinned
}

void Post::unarchive()
{
    archived = false;
}

bool Post::pinToProfile()
{
    if (archived)
    {
        return false;
    }
    pinnedToProfile = true;
    return true;
}

void Post::unpinFromProfile()
{
    pinnedToProfile = false;
}

void Post::setLoadingVersion(int version)
{
    loadingVersion = version;
}

int Post::getNextId()
{
    return nextId;
}

void Post::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
