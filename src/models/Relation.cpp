#include "models/Relation.h"


#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Relation::nextId = 1;

Relation::Relation(Kind relationKind, int fromAccountId, int toAccountId)
    : id(nextId),
      kind(relationKind),
      fromId(fromAccountId),
      toId(toAccountId),
      createdAt(Time::now())
{
    nextId++;
}

Relation::Relation()
    : id(0),
      kind(FOLLOW),
      fromId(0),
      toId(0),
      createdAt(Time::now())
{
}

int Relation::getId() const
{
    return id;
}

Relation::Kind Relation::getKind() const
{
    return kind;
}

int Relation::getFromId() const
{
    return fromId;
}

int Relation::getToId() const
{
    return toId;
}

Time Relation::getCreatedAt() const
{
    return createdAt;
}

void Relation::accept()
{
    if (kind != REQUEST)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only a pending follow request can be accepted.");
        return;   // the state does not change
    }
    kind = FOLLOW;
    createdAt = Time::now();
}

void Relation::decline()
{
    if (kind != REQUEST)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only a pending follow request can be declined.");
        return;
    }
    kind = DECLINED;
    createdAt = Time::now();
}

// Version 2 layout: Id first, then from Id, to Id, kind, created time.
void Relation::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, fromId);
    BinaryIO::writeInt32(out, toId);
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(kind));
    BinaryIO::writeInt64(out, createdAt.getSeconds());
}

void Relation::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    readSharedFields(in);
    if (id <= 0)
    {
        ErrorState::report(ErrorState::FILE, "follows.dat: a relation record has a damaged Id.");
        return;
    }

    // The next new relation must get a bigger Id than every loaded one.
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

void Relation::readVersion1(std::istream& in)
{
    readSharedFields(in);
    // The old layout had no Id: give this relation the next free one.
    id = nextId;
    nextId++;
}

void Relation::readSharedFields(std::istream& in)
{
    fromId = BinaryIO::readInt32(in);
    toId = BinaryIO::readInt32(in);
    std::uint8_t kindNumber = BinaryIO::readUInt8(in);
    createdAt = Time(BinaryIO::readInt64(in));

    if (kindNumber < FOLLOW || kindNumber > DECLINED || fromId <= 0 || toId <= 0 || fromId == toId)
    {
        ErrorState::report(ErrorState::FILE, "follows.dat: a relation record is damaged.");
        return;
    }
    kind = static_cast<Kind>(kindNumber);
}

int Relation::getNextId()
{
    return nextId;
}

void Relation::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
