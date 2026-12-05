#include "models/LostFoundPost.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

LostFoundPost::LostFoundPost(int authorId, const std::string& item, const std::string& where,
                             bool isLostItem, const std::string& details)
    : Post(authorId, NO_GROUP, details),
      itemName(item),
      place(where),
      lost(isLostItem),
      status(OPEN)
{
    if (item.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Name the item.");
        return;
    }
    if (where.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Say where it was lost or found.");
        return;
    }
    checkTextLength(item, MAX_NAME_LENGTH, "The item name");
    checkTextLength(where, MAX_NAME_LENGTH, "The place");
    if (ErrorState::hasError())
    {
        return;   // a check failed: no Id is used up
    }
    takeNextId();   // all checks passed
}

LostFoundPost::LostFoundPost()
    : Post(),
      lost(true),
      status(OPEN)
{
}

std::uint8_t LostFoundPost::getTypeTag() const
{
    return TAG_LOST_FOUND;
}

std::string LostFoundPost::getKindName() const
{
    return "Lost and found";
}

void LostFoundPost::paint(PostPainter& painter) const
{
    painter.showLostFound(itemName, place, lost, status == CLAIMED);
}

std::string LostFoundPost::getSearchText() const
{
    return itemName + " " + place + " " + getCaption();
}

std::string LostFoundPost::getShortText() const
{
    if (lost)
    {
        return "Lost: " + itemName + " (" + place + ")";
    }
    return "Found: " + itemName + " (" + place + ")";
}

std::string LostFoundPost::getItemName() const
{
    return itemName;
}

std::string LostFoundPost::getPlace() const
{
    return place;
}

bool LostFoundPost::isLost() const
{
    return lost;
}

bool LostFoundPost::isClaimed() const
{
    return status == CLAIMED;
}

bool LostFoundPost::claim(int accountId)
{
    if (accountId != getAuthorId() || status != OPEN)
    {
        return false;
    }
    status = CLAIMED;
    return true;
}

void LostFoundPost::write(std::ostream& out) const
{
    Post::write(out);
    BinaryIO::writeBool(out, lost);
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(status));
    BinaryIO::writeString(out, itemName);
    BinaryIO::writeString(out, place);
}

void LostFoundPost::read(std::istream& in)
{
    Post::read(in);
    lost = BinaryIO::readBool(in);
    std::uint8_t statusNumber = BinaryIO::readUInt8(in);
    itemName = BinaryIO::readString(in);
    place = BinaryIO::readString(in);
    if (statusNumber > CLAIMED || itemName.empty())
    {
        ErrorState::report(ErrorState::FILE, "posts.dat: a lost-and-found record is damaged.");
        return;
    }
    status = static_cast<Status>(statusNumber);
}
