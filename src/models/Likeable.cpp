#include "models/Likeable.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

Likeable::Likeable()
{
}

Likeable::~Likeable()
{
}

bool Likeable::toggleLike(int accountId)
{
    for (std::size_t i = 0; i < likerIds.size(); i++)
    {
        if (likerIds[i] == accountId)
        {
            likerIds.erase(likerIds.begin() + i);   // unlike
            return false;
        }
    }
    likerIds.push_back(accountId);                  // like
    return true;
}

bool Likeable::isLikedBy(int accountId) const
{
    for (std::size_t i = 0; i < likerIds.size(); i++)
    {
        if (likerIds[i] == accountId)
        {
            return true;
        }
    }
    return false;
}

int Likeable::getLikeCount() const
{
    return static_cast<int>(likerIds.size());
}

const DynamicArray<int>& Likeable::getLikerIds() const
{
    return likerIds;
}

void Likeable::removeLike(int accountId)
{
    if (isLikedBy(accountId))
    {
        toggleLike(accountId);
    }
}

void Likeable::writeLikes(std::ostream& out) const
{
    // A vector is never written in one go: count first, then each element.
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(likerIds.size()));
    for (std::size_t i = 0; i < likerIds.size(); i++)
    {
        BinaryIO::writeInt32(out, likerIds[i]);
    }
}

void Likeable::readLikes(std::istream& in)
{
    std::int32_t count = BinaryIO::readInt32(in);
    if (count < 0 || count > 1000000)
    {
        ErrorState::report(ErrorState::FILE, "A like list in the data file is damaged.");
        return;
    }
    likerIds.clear();
    for (std::int32_t i = 0; i < count; i++)
    {
        likerIds.push_back(BinaryIO::readInt32(in));
    }
}
