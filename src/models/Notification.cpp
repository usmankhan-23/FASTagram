#include "models/Notification.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Notification::nextId = 1;

Notification::Notification(int recipient, int actor, int post)
    : id(nextId),
      recipientId(recipient),
      actorId(actor),
      postId(post),
      createdAt(Time::now()),
      readFlag(false)
{
    nextId++;
}

Notification::Notification()
    : id(0),
      recipientId(0),
      actorId(0),
      postId(-1),
      createdAt(Time::now()),
      readFlag(false)
{
}

Notification::~Notification()
{
}

int Notification::getId() const
{
    return id;
}

int Notification::getRecipientId() const
{
    return recipientId;
}

int Notification::getActorId() const
{
    return actorId;
}

int Notification::getPostId() const
{
    return postId;
}

Time Notification::getCreatedAt() const
{
    return createdAt;
}

bool Notification::isRead() const
{
    return readFlag;
}

void Notification::markRead()
{
    readFlag = true;
}

// Layout: Id, recipient, actor, post, time, read flag.
void Notification::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, recipientId);
    BinaryIO::writeInt32(out, actorId);
    BinaryIO::writeInt32(out, postId);
    BinaryIO::writeInt64(out, createdAt.getSeconds());
    BinaryIO::writeBool(out, readFlag);
}

void Notification::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    recipientId = BinaryIO::readInt32(in);
    actorId = BinaryIO::readInt32(in);
    postId = BinaryIO::readInt32(in);
    createdAt = Time(BinaryIO::readInt64(in));
    readFlag = BinaryIO::readBool(in);
    if (id <= 0 || recipientId <= 0)
    {
        ErrorState::report(ErrorState::FILE, "notifications.dat: a notification record is damaged.");
        return;
    }
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int Notification::getNextId()
{
    return nextId;
}

void Notification::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
