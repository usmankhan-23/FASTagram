#pragma once

#include <cstdint>
#include <string>
#include "core/DynamicArray.h"

#include "core/Serializable.h"
#include "models/Message.h"

// Chat is a conversation between two accounts (feature M1).
//
// COMPOSITION: a chat OWNS its messages (created with "new", deleted in the
// destructor). It also computes its own summary line and unread count, so
// the chat list draws each row from the chat object instead of the screen
// putting it together.
//
// The chat record in messages.dat holds only the chat Id and the two account
// Ids; each message is a separate record that names its chat Id.
class Chat : public Serializable
{
public:
    static const std::uint8_t TAG_CHAT = 10;

    Chat(int firstAccountId, int secondAccountId);   // new chat (takes the next Id)
    Chat();                                          // for loading
    ~Chat() override;

    Chat(const Chat&) = delete;
    Chat& operator=(const Chat&) = delete;

    int getId() const;
    bool involves(int accountId) const;
    int getPartnerOf(int accountId) const;

    void addMessage(Message* message);   // takes ownership
    const DynamicArray<Message*>& getMessages() const;
    const Message* getLastMessage() const;   // nullptr if empty

    // M1: the row in the chat list, seen by "viewerId".
    std::string getSummaryFor(int viewerId) const;   // e.g. "You: see you at 3"
    int countUnreadFor(int viewerId) const;          // messages to the viewer not yet seen

    // M3: the viewer opened the chat / signed in.
    void markSeenBy(int viewerId);
    void markDeliveredTo(int viewerId);

    bool usesImage(const std::string& imageName) const;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

private:
    static int nextId;

    int id;
    int firstId;
    int secondId;
    DynamicArray<Message*> messages;
};
