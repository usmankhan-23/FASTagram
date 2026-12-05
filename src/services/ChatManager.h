#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "core/Time.h"
#include "models/Chat.h"
#include "services/FileManager.h"
#include "services/ImageStore.h"
#include "services/ImageUser.h"
#include "services/UserManager.h"

// ChatManager owns every chat (and through them every message).
// Features: M1 chat list, M2 chat screen, M3 delivery status, M6 the bot.
//
// OWNERSHIP: every Chat* was created with "new" and is deleted by this
// manager; each chat owns its messages. Stored in messages.dat (chat
// records first, then message records that name their chat Id).
//
// M6: when someone writes to an account that repliesAutomatically() (the
// bot), the reply is planned for a moment later; update() - called every
// frame by the Application - sends it when its time comes.
//
// It LISTENS for ACCOUNT_DELETED (that account's chats go) and is an
// ImageUser (photo messages keep their pictures alive). Blocked people's
// chats are hidden (handbook section 7).
class ChatManager : public InteractionListener, public ImageUser
{
public:
    static const int BOT_DELAY_SECONDS = 2;

    ChatManager(EventHub& eventHub, const UserManager& userManager, ImageStore& imageStore);
    ~ChatManager() override;

    ChatManager(const ChatManager&) = delete;
    ChatManager& operator=(const ChatManager&) = delete;

    bool loadMessages(const FileManager& files);
    void saveMessages(const FileManager& files);
    bool haveMessagesChanged() const;

    // M1: the viewer's chats, most recent first (blocked people left out).
    DynamicArray<Chat*> getChatsFor(int viewerId) const;
    Chat* findChat(int chatId) const;
    // The chat between two accounts, created if needed. Throws
    // validation error if one has blocked the other.
    Chat* openChat(int viewerId, int partnerId);
    int countUnreadChats(int viewerId) const;

    // M2: report a validation error for an empty text / missing picture.
    void sendText(int chatId, int senderId, const std::string& text);
    void sendPhoto(int chatId, int senderId, const std::string& imageName);

    // M3: the viewer opened the chat (their incoming messages are seen) /
    // signed in (messages waiting for them are delivered).
    void markChatSeen(int chatId, int viewerId);
    void markDeliveredFor(int viewerId);

    // M6: sends bot replies whose time has come.
    void update(const Time& now);

    bool usesImage(const std::string& imageName) const override;
    void onEvent(const InteractionEvent& event) override;

private:
    void afterSending(Chat& chat, int senderId, const std::string& preview);

    EventHub& events;
    const UserManager& users;
    ImageStore& images;
    DynamicArray<Chat*> chats;
    bool messagesChanged;

    // Planned bot replies (parallel lists, entry i belongs together).
    DynamicArray<int> replyChatIds;
    DynamicArray<int> replyBotIds;
    DynamicArray<std::string> replyTexts;
    DynamicArray<std::int64_t> replyDueSeconds;
};
