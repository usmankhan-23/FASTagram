#include "models/SavedItem.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

// No more collections per saved post than this (a damaged count is caught).
static const std::int32_t MAX_COLLECTIONS_PER_ITEM = 1000;

SavedItem::SavedItem(int owner, int post)
    : ownerId(owner),
      postId(post),
      savedAt(Time::now())
{
}

SavedItem::SavedItem()
    : ownerId(0),
      postId(0),
      savedAt(Time::now())
{
}

int SavedItem::getOwnerId() const
{
    return ownerId;
}

int SavedItem::getPostId() const
{
    return postId;
}

Time SavedItem::getSavedAt() const
{
    return savedAt;
}

const DynamicArray<int>& SavedItem::getCollectionIds() const
{
    return collectionIds;
}

bool SavedItem::isInCollection(int collectionId) const
{
    for (std::size_t i = 0; i < collectionIds.size(); i++)
    {
        if (collectionIds[i] == collectionId)
        {
            return true;
        }
    }
    return false;
}

void SavedItem::addToCollection(int collectionId)
{
    if (!isInCollection(collectionId))
    {
        collectionIds.push_back(collectionId);
    }
}

void SavedItem::removeFromCollection(int collectionId)
{
    for (std::size_t i = 0; i < collectionIds.size(); i++)
    {
        if (collectionIds[i] == collectionId)
        {
            collectionIds.erase(collectionIds.begin() + i);
            return;
        }
    }
}

void SavedItem::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, ownerId);
    BinaryIO::writeInt32(out, postId);
    BinaryIO::writeInt64(out, savedAt.getSeconds());
    // A list is never written in one go: the count first, then each element.
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(collectionIds.size()));
    for (std::size_t i = 0; i < collectionIds.size(); i++)
    {
        BinaryIO::writeInt32(out, collectionIds[i]);
    }
}

void SavedItem::read(std::istream& in)
{
    ownerId = BinaryIO::readInt32(in);
    postId = BinaryIO::readInt32(in);
    savedAt = Time(BinaryIO::readInt64(in));
    std::int32_t count = BinaryIO::readInt32(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (ownerId <= 0 || postId <= 0 || count < 0 || count > MAX_COLLECTIONS_PER_ITEM)
    {
        ErrorState::report(ErrorState::FILE, "saved.dat: a saved-post record is damaged.");
        return;
    }
    collectionIds.clear();
    for (std::int32_t i = 0; i < count; i++)
    {
        int collectionId = BinaryIO::readInt32(in);
        if (ErrorState::hasError())
        {
            return;
        }
        collectionIds.push_back(collectionId);
    }
}
