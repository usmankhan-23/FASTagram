#pragma once

#include "models/Account.h"

// A student society's account (A3, X5). It posts as the society, may
// publish notices (X2) and has a member list (kept by the GroupManager
// as member Ids in groups.dat).
class SocietyAccount : public Account
{
public:
    SocietyAccount(const std::string& username, const std::string& displayName,
                   const std::string& password);
    SocietyAccount();

    std::uint8_t getTypeTag() const override;
    std::string getTypeName() const override;
    bool canPostNotice() const override;
    bool hasSocietyPage() const override;
};
