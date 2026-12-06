#include "models/Collection.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Collection::nextId = 1;

Collection::Collection(int owner, const std::string& collectionName)
    : id(0),
      ownerId(owner),
      name(collectionName),
      createdAt(Time::now())
{
    checkName(collectionName);
    if (ErrorState::hasError())
    {
        return;   // the caller deletes this half-made object
    }
    id = nextId;
    nextId++;
}

Collection::Collection()
    : id(0),
      ownerId(0),
      name(""),
      createdAt(Time::now())
{
}

int Collection::getId() const
{
    return id;
}

int Collection::getOwnerId() const
{
    return ownerId;
}

std::string Collection::getName() const
{
    return name;
}

Time Collection::getCreatedAt() const
{
    return createdAt;
}

void Collection::rename(const std::string& newName)
{
    checkName(newName);
    if (ErrorState::hasError())
    {
        return;   // the old name stays
    }
    name = newName;
}

void Collection::checkName(const std::string& text)
{
    if (text.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Give the collection a name.");
        return;
    }
    if (static_cast<int>(text.size()) > MAX_NAME_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "A collection name can have at most " +
                                                       std::to_string(MAX_NAME_LENGTH) + " characters.");
    }
}

void Collection::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, ownerId);
    BinaryIO::writeInt64(out, createdAt.getSeconds());
    BinaryIO::writeString(out, name);
}

void Collection::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    ownerId = BinaryIO::readInt32(in);
    createdAt = Time(BinaryIO::readInt64(in));
    name = BinaryIO::readString(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (id <= 0 || ownerId <= 0 || name.empty() || static_cast<int>(name.size()) > MAX_NAME_LENGTH)
    {
        ErrorState::report(ErrorState::FILE, "saved.dat: a collection record is damaged.");
        return;
    }
    if (id >= nextId)
    {
        nextId = id + 1;   // a new collection must get a bigger Id
    }
}

int Collection::getNextId()
{
    return nextId;
}

void Collection::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
