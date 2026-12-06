#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/Serializable.h"
#include "core/Time.h"

// Listing - one item for sale (or a service offered) on the Campus
// Marketplace: a title, a description, a price in rupees, a category and
// condition, an optional picture, and a STATUS.
//
// STATE MACHINE (ENCAPSULATION): the status only changes through these
// defined steps, each of which refuses a wrong order:
//   AVAILABLE --reserveFor(buyer)--> RESERVED --markSold()--> SOLD
//   RESERVED  --releaseReservation()--> AVAILABLE
//   AVAILABLE --markSold()--> SOLD          (sold to someone off the app)
//   AVAILABLE / RESERVED --withdraw()--> WITHDRAWN --relist()--> AVAILABLE
// A SOLD listing never changes again. The MarketplaceManager checks WHO
// may take a step (only the seller); the listing checks WHICH steps are
// allowed from its current status.
class Listing : public Serializable
{
public:
    static const std::uint8_t TAG_LISTING = 1;   // record tag in market.dat

    enum Status { AVAILABLE = 0, RESERVED = 1, SOLD = 2, WITHDRAWN = 3 };
    enum Category { BOOKS = 0, ELECTRONICS = 1, FURNITURE = 2, CLOTHING = 3, STATIONERY = 4, SERVICES = 5, OTHER = 6 };
    static const int CATEGORY_COUNT = 7;
    enum Condition { BRAND_NEW = 0, LIKE_NEW = 1, GOOD = 2, FAIR = 3 };
    static const int CONDITION_COUNT = 4;

    static const int MAX_TITLE_LENGTH = 60;
    static const int MAX_DESCRIPTION_LENGTH = 500;
    static const int MAX_PRICE = 10000000;   // rupees

    // New listing: checks every rule (ErrorState) and only then takes an Id.
    Listing(int sellerId, const std::string& title, const std::string& description, int price,
            Category category, Condition condition, const std::string& imageName);
    Listing();   // for loading

    int getId() const;
    int getSellerId() const;
    std::string getTitle() const;
    std::string getDescription() const;
    int getPrice() const;
    Category getCategory() const;
    Condition getCondition() const;
    std::string getImageName() const;   // "" = no picture
    Status getStatus() const;
    int getBuyerId() const;             // -1 = nobody
    Time getCreatedAt() const;
    Time getUpdatedAt() const;
    bool isActive() const;              // AVAILABLE or RESERVED (shown when browsing)

    // People who said "I'm interested" (in order).
    const DynamicArray<int>& getInterestedIds() const;
    bool isInterested(int accountId) const;
    void addInterested(int accountId);
    void removeAccount(int accountId);   // interest, and a reservation for them

    // Editing (the seller) - checks the same rules as the constructor.
    void edit(const std::string& newTitle, const std::string& newDescription, int newPrice,
              Category newCategory, Condition newCondition);
    void setImageName(const std::string& newImageName);

    // The status steps (see above). Each reports a validation error and
    // changes nothing if it is not allowed now.
    void reserveFor(int buyerId);
    void releaseReservation();
    void markSold();
    void withdraw();
    void relist();

    bool isValid() const;   // false if the constructor found a broken rule

    std::string getSearchText() const;   // title, description, category

    static std::string getStatusName(int status);
    static std::string getCategoryName(int category);
    static std::string getConditionName(int condition);
    static std::string formatPrice(int price);   // "Rs 1,250" (0 = "Free")

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

private:
    static void checkFields(const std::string& title, const std::string& description, int price);

    static int nextId;
    int id;
    int sellerId;
    std::string title;
    std::string description;
    int price;
    Category category;
    Condition condition;
    std::string imageName;
    Status status;
    int buyerId;
    Time createdAt;
    Time updatedAt;
    DynamicArray<int> interestedIds;
};
