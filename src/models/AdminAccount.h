#pragma once

#include "models/Account.h"

// An administrator (A3). Admins may publish notices (X2) and delete any
// post (P5), but only a post's owner may edit it.
class AdminAccount : public Account
{
public:
    AdminAccount(const std::string& username, const std::string& displayName,
                 const std::string& password);
    AdminAccount();

    std::uint8_t getTypeTag() const override;
    std::string getTypeName() const override;
    bool canPostNotice() const override;
    bool canDeleteAnyPost() const override;
};
