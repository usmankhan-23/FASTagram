#pragma once

#include "models/Account.h"

// The built-in practice partner (M6). It is a normal account in users.dat,
// so it can be followed and chatted with like anyone else; the difference
// is that it answers messages by itself after a short delay (the
// ChatManager asks it for a reply through the virtual makeReply()).
class BotAccount : public Account
{
public:
    BotAccount(const std::string& username, const std::string& displayName,
               const std::string& password);
    BotAccount();

    std::uint8_t getTypeTag() const override;
    std::string getTypeName() const override;
    bool repliesAutomatically() const override;

    // Picks a friendly answer by looking for a few key words.
    std::string makeReply(const std::string& message) const override;
};
