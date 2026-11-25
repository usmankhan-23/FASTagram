#include "services/AccountFactory.h"

#include "core/FileException.h"
#include "core/RollNumber.h"
#include "core/ValidationException.h"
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
    throw FileException("users.dat: unknown account type tag " + std::to_string(typeTag) + ".");
}

Account* AccountFactory::createNew(std::uint8_t typeTag, const std::string& username,
                                   const std::string& displayName, const std::string& password,
                                   const std::string& rollNumberText)
{
    switch (typeTag)
    {
    case Account::TAG_STUDENT:
        if (rollNumberText.empty())
        {
            throw ValidationException("Students need a roll number.");
        }
        // RollNumber checks its own format (throws if wrong).
        return new StudentAccount(username, displayName, password, RollNumber(rollNumberText));
    case Account::TAG_FACULTY:
        return new FacultyAccount(username, displayName, password, "");
    case Account::TAG_SOCIETY:
        return new SocietyAccount(username, displayName, password);
    case Account::TAG_ADMIN:
        return new AdminAccount(username, displayName, password);
    case Account::TAG_BOT:
        return new BotAccount(username, displayName, password);
    }
    throw ValidationException("Please choose an account type.");
}
