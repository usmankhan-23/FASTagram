#pragma once

#include <cstdint>

#include "core/Serializable.h"

// ModerationStanding - one account's record with the moderators: how many
// of their posts were REMOVED after reports (strikes), and whether they
// may still post anonymously. A ban is a defined step: addStrike() bans
// the account at BAN_AFTER_STRIKES; only liftBan() (an admin) undoes it.
class ModerationStanding : public Serializable
{
public:
    static const std::uint8_t TAG_STANDING = 2;   // record tag in moderation.dat
    static const int BAN_AFTER_STRIKES = 2;

    explicit ModerationStanding(int accountId);
    ModerationStanding();   // for loading

    int getAccountId() const;
    int getStrikes() const;
    bool isBannedFromAnonymous() const;

    void addStrike();   // bans at BAN_AFTER_STRIKES
    void liftBan();     // strikes back to 0

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    int accountId;
    int strikes;
    bool banned;
};
