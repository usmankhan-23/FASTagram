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
// The chat record in messages.dat holds only the chat Id, the two account
// Ids and (version 2) the request state; each message is a separate record
// that names its chat Id.
//
// M5 MESSAGE REQUESTS: a chat started by someone the other person does not
// follow is a REQUEST until the other person accepts it. requestFromId is
// the Id of the person who started it (0 = a normal conversation). The
// state only changes through acceptRequest() - there is no way back.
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
    Message* findMessage(int messageId) const;   // nullptr if it is not in this chat

    // M5: request state.
    void startAsRequestFrom(int requesterId);   // only for a new, empty chat
    bool isRequest() const;
    int getRequestFromId() const;                // 0 = a normal conversation
    bool isRequestTo(int accountId) const;      // waiting for THIS person's answer
    void acceptRequest();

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

    // The layout of the file being loaded (1 = no request state).
    static void setLoadingVersion(int version);

private:
    static int nextId;
    static int loadingVersion;

    int id;
    int firstId;
    int secondId;
    int requestFromId;
    DynamicArray<Message*> messages;
};
