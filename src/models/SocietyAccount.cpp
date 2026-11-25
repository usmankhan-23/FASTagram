#include "models/SocietyAccount.h"

SocietyAccount::SocietyAccount(const std::string& username, const std::string& displayName,
                               const std::string& password)
    : Account(username, displayName, password)
{
}

SocietyAccount::SocietyAccount()
    : Account()
{
}

std::uint8_t SocietyAccount::getTypeTag() const
{
    return TAG_SOCIETY;
}

std::string SocietyAccount::getTypeName() const
{
    return "Society";
}

bool SocietyAccount::canPostNotice() const
{
    return true;
}

bool SocietyAccount::hasSocietyPage() const
{
    return true;
}
