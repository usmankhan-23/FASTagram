#pragma once

#include "models/Post.h"

// X4: a lost or found item, with the place and a status that moves from
// OPEN to CLAIMED. Only the person who posted it may claim it.
//
// The status changes through a DEFINED STEP (claim()), never by writing a
// raw value: claim() checks who is asking and that the item is still open.
class LostFoundPost : public Post
{
public:
    enum Status { OPEN = 0, CLAIMED = 1 };

    static const int MAX_NAME_LENGTH = 60;

    LostFoundPost(int authorId, const std::string& itemName, const std::string& place,
                  bool lost, const std::string& details);
    LostFoundPost();

    std::uint8_t getTypeTag() const override;
    std::string getKindName() const override;
    void paint(PostPainter& painter) const override;
    std::string getSearchText() const override;
    std::string getShortText() const override;

    std::string getItemName() const;
    std::string getPlace() const;
    bool isLost() const;
    bool isClaimed() const;

    // OPEN -> CLAIMED. Returns false (nothing changes) if "accountId" is not
    // the poster or the item was already claimed.
    bool claim(int accountId) override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string itemName;
    std::string place;
    bool lost;
    Status status;
};
