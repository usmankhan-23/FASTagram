#pragma once

#include <cstdint>
#include <string>

#include "models/Account.h"

// AccountFactory decides WHICH Account class to create (D1, A1).
//
// - When loading users.dat, the manager reads the one-byte type tag and
//   asks the factory for an empty object of the right class; the object
//   then reads the rest of its record itself.
// - When signing up, the screen passes the chosen kind (a type tag) and
//   the form's text; the factory creates the matching account.
// So no screen ever writes "new StudentAccount(...)" itself.
//
// The caller OWNS the returned object (it was created with "new").
class AccountFactory
{
public:
    // Empty account for loading. Reports a file error (ErrorState) for an unknown tag.
    static Account* createEmpty(std::uint8_t typeTag);

    // New account from a sign-up form. Reports a validation error (ErrorState) if any
    // value breaks the rules (the account classes check them).
    static Account* createNew(std::uint8_t typeTag, const std::string& username,
                              const std::string& displayName, const std::string& password,
                              const std::string& rollNumberText);

private:
    // Deletes an account whose constructor reported a broken rule.
    static Account* keepIfValid(Account* account);
};
