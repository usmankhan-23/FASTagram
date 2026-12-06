#pragma once

#include <cstdint>
#include <string>

#include "core/Serializable.h"
#include "core/Time.h"

// ItemInfo (Lost and Found 2.0) - the extra facts of a lost or found item
// that the LostFoundPost (X4) does not hold: a CATEGORY, its colour, WHEN
// it was lost or found, and a PRIVATE identifying detail (for example
// "a sticker of a cat inside the cover") that only the person who posted
// the item ever sees - it helps them check whether a claim is honest.
//
// A separate record (lostfound.dat) linked BY POST ID, so posts.dat keeps
// its layout; items posted before this existed simply use the defaults.
class ItemInfo : public Serializable
{
public:
    static const std::uint8_t TAG_ITEM = 1;   // record tag in lostfound.dat

    enum Category { ELECTRONICS = 0, ID_CARD = 1, KEYS = 2, BOOKS = 3, CLOTHING = 4, BAG = 5, WALLET = 6,
                    BOTTLE = 7, OTHER = 8 };
    static const int CATEGORY_COUNT = 9;
    static const int MAX_COLOUR_LENGTH = 20;
    static const int MAX_SECRET_LENGTH = 120;

    // Reports a validation error (ErrorState) if a field is too long.
    ItemInfo(int postId, Category category, const std::string& colour, const Time& happenedAt,
             const std::string& privateDetail);
    ItemInfo();   // for loading (and the defaults of an older item)

    int getPostId() const;
    Category getCategory() const;
    std::string getColour() const;
    Time getHappenedAt() const;            // when it was lost or found
    std::string getPrivateDetail() const;  // the manager only gives it to the poster

    static std::string getCategoryName(int category);

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    int postId;
    Category category;
    std::string colour;
    Time happenedAt;
    std::string privateDetail;
};
