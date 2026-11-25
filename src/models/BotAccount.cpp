#include "models/BotAccount.h"

#include "core/TextParser.h"

BotAccount::BotAccount(const std::string& username, const std::string& displayName,
                       const std::string& password)
    : Account(username, displayName, password)
{
}

BotAccount::BotAccount()
    : Account()
{
}

std::uint8_t BotAccount::getTypeTag() const
{
    return TAG_BOT;
}

std::string BotAccount::getTypeName() const
{
    return "Bot";
}

bool BotAccount::repliesAutomatically() const
{
    return true;
}

std::string BotAccount::makeReply(const std::string& message) const
{
    if (TextParser::containsIgnoringCase(message, "hello") ||
        TextParser::containsIgnoringCase(message, "hey") ||
        TextParser::containsIgnoringCase(message, "salam"))
    {
        return "Hi! I am the FASTagram practice partner. Try sending me a photo too.";
    }
    if (TextParser::containsIgnoringCase(message, "exam") ||
        TextParser::containsIgnoringCase(message, "quiz"))
    {
        return "Good luck! A short study group might help - see the Campus board.";
    }
    if (TextParser::containsIgnoringCase(message, "?"))
    {
        return "Good question! I am only a practice bot, but I read every message.";
    }
    if (message.empty())
    {
        return "Nice picture!";
    }
    return "Got it: \"" + message + "\". Your message was delivered and seen.";
}
