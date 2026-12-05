#include "models/Comment.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Comment::nextId = 1;

Comment::Comment(int post, int parentCommentId, int author, const std::string& commentText)
    : id(0),
      postId(post),
      parentId(parentCommentId),
      authorId(author),
      text(commentText),
      createdAt(Time::now())
{
    if (commentText.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Write something first.");
        return;
    }
    if (static_cast<int>(commentText.size()) > MAX_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Comments are at most 300 characters.");
        return;
    }
    id = nextId;
    nextId++;
}

Comment::Comment()
    : id(0),
      postId(0),
      parentId(-1),
      authorId(0),
      createdAt(Time::now())
{
}

Comment::~Comment()
{
    // This comment owns its replies, so it deletes them. Each reply's own
    // destructor then deletes ITS replies, and so on down the tree.
    for (std::size_t i = 0; i < replies.size(); i++)
    {
        delete replies[i];
    }
}

int Comment::getId() const
{
    return id;
}

int Comment::getPostId() const
{
    return postId;
}

int Comment::getParentId() const
{
    return parentId;
}

int Comment::getAuthorId() const
{
    return authorId;
}

std::string Comment::getText() const
{
    return text;
}

Time Comment::getCreatedAt() const
{
    return createdAt;
}

void Comment::addReply(Comment* reply)
{
    replies.push_back(reply);
}

const DynamicArray<Comment*>& Comment::getReplies() const
{
    return replies;
}

int Comment::countAllReplies() const
{
    int count = 0;
    for (std::size_t i = 0; i < replies.size(); i++)
    {
        count += 1 + replies[i]->countAllReplies();
    }
    return count;
}

Comment* Comment::findInTree(int commentId)
{
    if (id == commentId)
    {
        return this;   // "this" is a pointer to the object the function runs on
    }
    for (std::size_t i = 0; i < replies.size(); i++)
    {
        Comment* found = replies[i]->findInTree(commentId);
        if (found != nullptr)
        {
            return found;
        }
    }
    return nullptr;
}

bool Comment::deleteReply(int commentId)
{
    for (std::size_t i = 0; i < replies.size(); i++)
    {
        if (replies[i]->getId() == commentId)
        {
            delete replies[i];   // also deletes the reply's own replies
            replies.erase(replies.begin() + i);
            return true;
        }
        if (replies[i]->deleteReply(commentId))
        {
            return true;
        }
    }
    return false;
}

void Comment::removeEverythingBy(int accountId)
{
    removeLike(accountId);
    for (std::size_t i = 0; i < replies.size();)
    {
        if (replies[i]->getAuthorId() == accountId)
        {
            delete replies[i];
            replies.erase(replies.begin() + i);
        }
        else
        {
            replies[i]->removeEverythingBy(accountId);
            i++;
        }
    }
}

// Layout: Id, post Id, parent Id, author Id, time, text, likes.
// The replies are NOT written here: each reply is its own record.
void Comment::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, postId);
    BinaryIO::writeInt32(out, parentId);
    BinaryIO::writeInt32(out, authorId);
    BinaryIO::writeInt64(out, createdAt.getSeconds());
    BinaryIO::writeString(out, text);
    writeLikes(out);
}

void Comment::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    postId = BinaryIO::readInt32(in);
    parentId = BinaryIO::readInt32(in);
    authorId = BinaryIO::readInt32(in);
    createdAt = Time(BinaryIO::readInt64(in));
    text = BinaryIO::readString(in);
    readLikes(in);

    if (id <= 0 || postId <= 0 || authorId <= 0 || text.empty())
    {
        ErrorState::report(ErrorState::FILE, "comments.dat: a comment record is damaged.");
        return;
    }
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int Comment::getNextId()
{
    return nextId;
}

void Comment::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
