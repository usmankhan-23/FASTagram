#include "services/AccountFactory.h"

#include "core/ErrorState.h"
#include "core/RollNumber.h"
#include "models/AdminAccount.h"
#include "models/BotAccount.h"
#include "models/FacultyAccount.h"
#include "models/SocietyAccount.h"
#include "models/StudentAccount.h"

Account* AccountFactory::createEmpty(std::uint8_t typeTag)
{
    switch (typeTag)
    {
    case Account::TAG_STUDENT: return new StudentAccount();
    case Account::TAG_FACULTY: return new FacultyAccount();
    case Account::TAG_SOCIETY: return new SocietyAccount();
    case Account::TAG_ADMIN:   return new AdminAccount();
    case Account::TAG_BOT:     return new BotAccount();
    }
    ErrorState::report(ErrorState::FILE, "users.dat: unknown account type tag " + std::to_string(typeTag) + ".");
    return nullptr;
}

Account* AccountFactory::createNew(std::uint8_t typeTag, const std::string& username,
                                   const std::string& displayName, const std::string& password,
                                   const std::string& rollNumberText)
{
    switch (typeTag)
    {
    case Account::TAG_STUDENT:
    {
        if (rollNumberText.empty())
        {
            ErrorState::report(ErrorState::VALIDATION, "Students need a roll number.");
            return nullptr;
        }
        // RollNumber checks its own format (reports an error if wrong).
        RollNumber rollNumber(rollNumberText);
        if (ErrorState::hasError())
        {
            return nullptr;
        }
        return keepIfValid(new StudentAccount(username, displayName, password, rollNumber));
    }
    case Account::TAG_FACULTY:
        return keepIfValid(new FacultyAccount(username, displayName, password, ""));
    case Account::TAG_SOCIETY:
        return keepIfValid(new SocietyAccount(username, displayName, password));
    case Account::TAG_ADMIN:
        return keepIfValid(new AdminAccount(username, displayName, password));
    case Account::TAG_BOT:
        return keepIfValid(new BotAccount(username, displayName, password));
    }
    ErrorState::report(ErrorState::VALIDATION, "Please choose an account type.");
    return nullptr;
}

// A constructor that found a broken rule has reported it: the half-made
// account is deleted here, so an invalid account never leaves the factory.
Account* AccountFactory::keepIfValid(Account* account)
{
    if (ErrorState::hasError())
    {
        delete account;
        return nullptr;
    }
    return account;
}
