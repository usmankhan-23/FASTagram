#pragma once

#include <cstdint>
#include <string>

#include "core/Serializable.h"
#include "core/Time.h"

// Claim (Lost and Found 2.0) - someone answers an item:
//   - on a FOUND item: "This is mine" (with a description that proves it),
//   - on a LOST item:  "I found it" (where it is now).
// The person who posted the item then ACCEPTS one claim (the item becomes
// resolved) or REJECTS it. STATE MACHINE with defined steps only:
//   PENDING --accept()--> ACCEPTED,  PENDING --reject()--> REJECTED,
//   PENDING --withdraw()--> WITHDRAWN.  Nothing leaves the final states.
class Claim : public Serializable
{
public:
    static const std::uint8_t TAG_CLAIM = 2;   // record tag in lostfound.dat
    enum Status { PENDING = 0, ACCEPTED = 1, REJECTED = 2, WITHDRAWN = 3 };
    static const int MIN_MESSAGE_LENGTH = 10;
    static const int MAX_MESSAGE_LENGTH = 300;

    // Reports a validation error (ErrorState) if the message is too short or long.
    Claim(int postId, int claimantId, const std::string& message);
    Claim();   // for loading

    int getId() const;
    int getPostId() const;
    int getClaimantId() const;
    std::string getMessage() const;
    Status getStatus() const;
    Time getCreatedAt() const;
    Time getResolvedAt() const;

    void accept();
    void reject();
    void withdraw();
    bool isValid() const;

    static std::string getStatusName(int status);

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

private:
    void finish(Status finalStatus, const std::string& what);

    static int nextId;
    int id;
    int postId;
    int claimantId;
    std::string message;
    Status status;
    Time createdAt;
    Time resolvedAt;
};
