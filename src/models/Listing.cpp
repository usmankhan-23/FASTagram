#include "models/Listing.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Listing::nextId = 1;

Listing::Listing(int seller, const std::string& itemTitle, const std::string& itemDescription, int itemPrice,
                 Category itemCategory, Condition itemCondition, const std::string& picture)
    : id(0),
      sellerId(seller),
      title(itemTitle),
      description(itemDescription),
      price(itemPrice),
      category(itemCategory),
      condition(itemCondition),
      imageName(picture),
      status(AVAILABLE),
      buyerId(-1),
      createdAt(Time::now()),
      updatedAt(Time::now())
{
    checkFields(itemTitle, itemDescription, itemPrice);
    if (ErrorState::hasError())
    {
        return;   // no Id is used up; the caller deletes this object
    }
    id = nextId;
    nextId++;
}

Listing::Listing()
    : id(0), sellerId(0), title(""), description(""), price(0), category(OTHER), condition(GOOD),
      imageName(""), status(AVAILABLE), buyerId(-1), createdAt(Time::now()), updatedAt(Time::now())
{
}

void Listing::checkFields(const std::string& itemTitle, const std::string& itemDescription, int itemPrice)
{
    if (itemTitle.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Give the listing a title.");
        return;
    }
    if (static_cast<int>(itemTitle.size()) > MAX_TITLE_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "The title can have at most " + std::to_string(MAX_TITLE_LENGTH) +
                                                       " characters.");
        return;
    }
    if (static_cast<int>(itemDescription.size()) > MAX_DESCRIPTION_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "The description can have at most " +
                                                       std::to_string(MAX_DESCRIPTION_LENGTH) + " characters.");
        return;
    }
    if (itemPrice < 0 || itemPrice > MAX_PRICE)
    {
        ErrorState::report(ErrorState::VALIDATION, "Enter a price between 0 (free) and " +
                                                       formatPrice(MAX_PRICE) + ".");
    }
}

bool Listing::isValid() const { return id > 0; }
int Listing::getId() const { return id; }
int Listing::getSellerId() const { return sellerId; }
std::string Listing::getTitle() const { return title; }
std::string Listing::getDescription() const { return description; }
int Listing::getPrice() const { return price; }
Listing::Category Listing::getCategory() const { return category; }
Listing::Condition Listing::getCondition() const { return condition; }
std::string Listing::getImageName() const { return imageName; }
Listing::Status Listing::getStatus() const { return status; }
int Listing::getBuyerId() const { return buyerId; }
Time Listing::getCreatedAt() const { return createdAt; }
Time Listing::getUpdatedAt() const { return updatedAt; }
bool Listing::isActive() const { return status == AVAILABLE || status == RESERVED; }
const DynamicArray<int>& Listing::getInterestedIds() const { return interestedIds; }

bool Listing::isInterested(int accountId) const
{
    for (std::size_t i = 0; i < interestedIds.size(); i++)
    {
        if (interestedIds[i] == accountId)
        {
            return true;
        }
    }
    return false;
}

void Listing::addInterested(int accountId)
{
    if (!isInterested(accountId))
    {
        interestedIds.push_back(accountId);
    }
}

void Listing::removeAccount(int accountId)
{
    for (std::size_t i = 0; i < interestedIds.size(); i++)
    {
        if (interestedIds[i] == accountId)
        {
            interestedIds.erase(interestedIds.begin() + i);
            break;
        }
    }
    if (buyerId == accountId && status == RESERVED)
    {
        status = AVAILABLE;   // the reservation was for a deleted account
        buyerId = -1;
        updatedAt = Time::now();
    }
}

void Listing::edit(const std::string& newTitle, const std::string& newDescription, int newPrice,
                   Category newCategory, Condition newCondition)
{
    if (status == SOLD)
    {
        ErrorState::report(ErrorState::VALIDATION, "A sold listing cannot be changed.");
        return;
    }
    checkFields(newTitle, newDescription, newPrice);
    if (ErrorState::hasError())
    {
        return;
    }
    title = newTitle;
    description = newDescription;
    price = newPrice;
    category = newCategory;
    condition = newCondition;
    updatedAt = Time::now();
}

void Listing::setImageName(const std::string& newImageName)
{
    imageName = newImageName;
    updatedAt = Time::now();
}

void Listing::reserveFor(int buyer)
{
    if (status != AVAILABLE)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only an available listing can be reserved.");
        return;
    }
    if (buyer <= 0 || buyer == sellerId)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose who the item is reserved for.");
        return;
    }
    status = RESERVED;
    buyerId = buyer;
    updatedAt = Time::now();
}

void Listing::releaseReservation()
{
    if (status != RESERVED)
    {
        ErrorState::report(ErrorState::VALIDATION, "The listing is not reserved.");
        return;
    }
    status = AVAILABLE;
    buyerId = -1;
    updatedAt = Time::now();
}

void Listing::markSold()
{
    if (status != AVAILABLE && status != RESERVED)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only an available or reserved listing can be marked sold.");
        return;
    }
    status = SOLD;
    updatedAt = Time::now();
}

void Listing::withdraw()
{
    if (status != AVAILABLE && status != RESERVED)
    {
        ErrorState::report(ErrorState::VALIDATION, "This listing cannot be withdrawn.");
        return;
    }
    status = WITHDRAWN;
    buyerId = -1;
    updatedAt = Time::now();
}

void Listing::relist()
{
    if (status != WITHDRAWN)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only a withdrawn listing can be listed again.");
        return;
    }
    status = AVAILABLE;
    updatedAt = Time::now();
}

std::string Listing::getSearchText() const
{
    return title + " " + description + " " + getCategoryName(category);
}

std::string Listing::getStatusName(int value)
{
    switch (value)
    {
    case AVAILABLE: return "Available";
    case RESERVED:  return "Reserved";
    case SOLD:      return "Sold";
    default:        return "Withdrawn";
    }
}

std::string Listing::getCategoryName(int value)
{
    switch (value)
    {
    case BOOKS:       return "Books";
    case ELECTRONICS: return "Electronics";
    case FURNITURE:   return "Furniture";
    case CLOTHING:    return "Clothing";
    case STATIONERY:  return "Stationery";
    case SERVICES:    return "Services";
    default:          return "Other";
    }
}

std::string Listing::getConditionName(int value)
{
    switch (value)
    {
    case BRAND_NEW: return "New";
    case LIKE_NEW:  return "Like new";
    case GOOD:      return "Good";
    default:        return "Fair";
    }
}

std::string Listing::formatPrice(int amount)
{
    if (amount == 0)
    {
        return "Free";
    }
    // Thousands separators, e.g. 1250000 -> "1,250,000".
    std::string digits = std::to_string(amount);
    std::string grouped = "";
    int counter = 0;
    for (std::size_t i = digits.size(); i > 0; i--)
    {
        if (counter > 0 && counter % 3 == 0)
        {
            grouped = "," + grouped;
        }
        grouped = digits[i - 1] + grouped;
        counter++;
    }
    return "Rs " + grouped;
}

void Listing::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, sellerId);
    BinaryIO::writeInt32(out, price);
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(category));
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(condition));
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(status));
    BinaryIO::writeInt32(out, buyerId);
    BinaryIO::writeInt64(out, createdAt.getSeconds());
    BinaryIO::writeInt64(out, updatedAt.getSeconds());
    BinaryIO::writeString(out, title);
    BinaryIO::writeString(out, description);
    BinaryIO::writeString(out, imageName);
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(interestedIds.size()));
    for (std::size_t i = 0; i < interestedIds.size(); i++)
    {
        BinaryIO::writeInt32(out, interestedIds[i]);
    }
}

void Listing::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    sellerId = BinaryIO::readInt32(in);
    price = BinaryIO::readInt32(in);
    std::uint8_t categoryNumber = BinaryIO::readUInt8(in);
    std::uint8_t conditionNumber = BinaryIO::readUInt8(in);
    std::uint8_t statusNumber = BinaryIO::readUInt8(in);
    buyerId = BinaryIO::readInt32(in);
    createdAt = Time(BinaryIO::readInt64(in));
    updatedAt = Time(BinaryIO::readInt64(in));
    title = BinaryIO::readString(in);
    description = BinaryIO::readString(in);
    imageName = BinaryIO::readString(in);
    std::int32_t count = BinaryIO::readInt32(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (id <= 0 || sellerId <= 0 || price < 0 || price > MAX_PRICE || categoryNumber >= CATEGORY_COUNT ||
        conditionNumber >= CONDITION_COUNT || statusNumber > WITHDRAWN || title.empty() || count < 0 ||
        count > 100000)
    {
        ErrorState::report(ErrorState::FILE, "market.dat: a listing record is damaged.");
        return;
    }
    category = static_cast<Category>(categoryNumber);
    condition = static_cast<Condition>(conditionNumber);
    status = static_cast<Status>(statusNumber);
    interestedIds.clear();
    for (std::int32_t i = 0; i < count; i++)
    {
        int accountId = BinaryIO::readInt32(in);
        if (ErrorState::hasError())
        {
            return;
        }
        interestedIds.push_back(accountId);
    }
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int Listing::getNextId() { return nextId; }

void Listing::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
