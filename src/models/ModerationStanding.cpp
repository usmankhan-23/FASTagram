#include "models/ModerationStanding.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

ModerationStanding::ModerationStanding(int account)
    : accountId(account),
      strikes(0),
      banned(false)
{
}

ModerationStanding::ModerationStanding()
    : ModerationStanding(0)
{
}

int ModerationStanding::getAccountId() const { return accountId; }
int ModerationStanding::getStrikes() const { return strikes; }
bool ModerationStanding::isBannedFromAnonymous() const { return banned; }

void ModerationStanding::addStrike()
{
    strikes++;
    if (strikes >= BAN_AFTER_STRIKES)
    {
        banned = true;
    }
}

void ModerationStanding::liftBan()
{
    strikes = 0;
    banned = false;
}

void ModerationStanding::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, accountId);
    BinaryIO::writeInt32(out, strikes);
    BinaryIO::writeBool(out, banned);
}

void ModerationStanding::read(std::istream& in)
{
    accountId = BinaryIO::readInt32(in);
    strikes = BinaryIO::readInt32(in);
    banned = BinaryIO::readBool(in);
    if (accountId <= 0 || strikes < 0 || strikes > 1000)
    {
        ErrorState::report(ErrorState::FILE, "moderation.dat: an account standing is damaged.");
    }
}
