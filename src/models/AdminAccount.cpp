#include "models/AdminAccount.h"

AdminAccount::AdminAccount(const std::string& username, const std::string& displayName,
                           const std::string& password)
    : Account(username, displayName, password)
{
}

AdminAccount::AdminAccount()
    : Account()
{
}

std::uint8_t AdminAccount::getTypeTag() const
{
    return TAG_ADMIN;
}

std::string AdminAccount::getTypeName() const
{
    return "Admin";
}

bool AdminAccount::canPostNotice() const
{
    return true;
}

bool AdminAccount::canDeleteAnyPost() const
{
    return true;
}
