#include "models/ItemInfo.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

ItemInfo::ItemInfo(int itemPostId, Category itemCategory, const std::string& itemColour, const Time& when,
                   const std::string& detail)
    : postId(itemPostId),
      category(itemCategory),
      colour(itemColour),
      happenedAt(when),
      privateDetail(detail)
{
    if (static_cast<int>(itemColour.size()) > MAX_COLOUR_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "The colour can have at most " +
                                                       std::to_string(MAX_COLOUR_LENGTH) + " characters.");
        return;
    }
    if (static_cast<int>(detail.size()) > MAX_SECRET_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "The private detail can have at most " +
                                                       std::to_string(MAX_SECRET_LENGTH) + " characters.");
    }
}

ItemInfo::ItemInfo()
    : postId(0), category(OTHER), colour(""), happenedAt(Time(0)), privateDetail("")
{
}

int ItemInfo::getPostId() const { return postId; }
ItemInfo::Category ItemInfo::getCategory() const { return category; }
std::string ItemInfo::getColour() const { return colour; }
Time ItemInfo::getHappenedAt() const { return happenedAt; }
std::string ItemInfo::getPrivateDetail() const { return privateDetail; }

std::string ItemInfo::getCategoryName(int value)
{
    switch (value)
    {
    case ELECTRONICS: return "Electronics";
    case ID_CARD:     return "ID card";
    case KEYS:        return "Keys";
    case BOOKS:       return "Books";
    case CLOTHING:    return "Clothing";
    case BAG:         return "Bag";
    case WALLET:      return "Wallet";
    case BOTTLE:      return "Bottle";
    default:          return "Other";
    }
}

void ItemInfo::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, postId);
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(category));
    BinaryIO::writeInt64(out, happenedAt.getSeconds());
    BinaryIO::writeString(out, colour);
    BinaryIO::writeString(out, privateDetail);
}

void ItemInfo::read(std::istream& in)
{
    postId = BinaryIO::readInt32(in);
    std::uint8_t categoryNumber = BinaryIO::readUInt8(in);
    happenedAt = Time(BinaryIO::readInt64(in));
    colour = BinaryIO::readString(in);
    privateDetail = BinaryIO::readString(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (postId <= 0 || categoryNumber >= CATEGORY_COUNT || static_cast<int>(colour.size()) > MAX_COLOUR_LENGTH ||
        static_cast<int>(privateDetail.size()) > MAX_SECRET_LENGTH)
    {
        ErrorState::report(ErrorState::FILE, "lostfound.dat: an item record is damaged.");
        return;
    }
    category = static_cast<Category>(categoryNumber);
}
