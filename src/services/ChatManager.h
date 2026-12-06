#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "core/Time.h"
#include "models/Chat.h"
#include "models/ReactionSet.h"
#include "services/FileManager.h"
#include "services/ImageStore.h"
#include "services/ImageUser.h"
#include "services/UserManager.h"

// ChatManager owns every chat (and through them every message).
// Features: M1 chat list, M2 chat screen, M3 delivery status, M4 unsend and
// reactions, M5 message requests, M6 the bot, I4 shared posts and S4 story
// replies (both are messages in the normal chat - no second messaging system).
//
// OWNERSHIP: every Chat* was created with "new" and is deleted by this
// manager; each chat owns its messages. Stored in messages.dat (chat
// records first, then message records that name their chat Id). The file is
// at version 2 (reactions, unsent flag, request state); version-1 files are
// still read and are rewritten as version 2 at the next save.
//
// M5: a chat that someone starts with a person who does NOT follow them is a
// MESSAGE REQUEST. It is listed under "Requests" for the other person, who
// can accept it (it becomes a normal chat - the same chat, no duplicate) or
// decline it (the chat is deleted). Until then only the requester can write.
//
// M6: when someone writes to an account that repliesAutomatically() (the
// bot), the reply is planned for a moment later; update() - called every
// frame by the Application - sends it when its time comes.
//
// It LISTENS for ACCOUNT_DELETED (that account's chats and reactions go)
// and is an ImageUser (photo messages keep their pictures alive). Blocked
// people's chats are hidden and nobody can write across a block (section 7).
class ChatManager : public InteractionListener, public ImageUser
{
public:
    static const int BOT_DELAY_SECONDS = 2;
    static const std::int32_t MESSAGES_FILE_VERSION = 2;

    ChatManager(EventHub& eventHub, const UserManager& userManager, ImageStore& imageStore);
    ~ChatManager() override;

    ChatManager(const ChatManager&) = delete;
    ChatManager& operator=(const ChatManager&) = delete;

    bool loadMessages(const FileManager& files);
    void saveMessages(const FileManager& files);
    bool haveMessagesChanged() const;

    // M1: the viewer's chats, most recent first (blocked people and requests
    // waiting for the viewer's answer left out).
    DynamicArray<Chat*> getChatsFor(int viewerId) const;
    Chat* findChat(int chatId) const;

    // The chat between two accounts, created if needed (as a request if the
    // partner does not follow the viewer). Reports a validation error and
    // returns nullptr if one has blocked the other.
    Chat* openChat(int viewerId, int partnerId);
    int countUnreadChats(int viewerId) const;

    // --- M5: message requests ---
    // Requests waiting for the viewer's answer (with at least one message).
    DynamicArray<Chat*> getRequestsFor(int viewerId) const;
    int countRequests(int viewerId) const;
    // Only the person the request was sent to can answer it.
    void acceptRequest(int chatId, int viewerId);
    void declineRequest(int chatId, int viewerId);   // deletes the chat

    // --- M2: sending (each reports a validation error if not allowed) ---
    void sendText(int chatId, int senderId, const std::string& text);
    void sendPhoto(int chatId, int senderId, const std::string& imageName);
    // B1: a video imported with ImageStore::importVideo(..., "chat", ...).
    void sendVideo(int chatId, int senderId, const VideoClip& video);

    // I4: shares a post with someone (opening the chat if needed) and
    // returns the chat, or nullptr with a validation error. The caller checks
    // that the SENDER may see the post; the chat screen checks the reader.
    Chat* sharePost(int senderId, int recipientId, int postId);

    // S4: a reply to a story, delivered into the chat with the story's owner.
    // The caller checks that the sender may see the story.
    Chat* sendStoryReply(int senderId, int storyOwnerId, int storyId,
                         const std::string& storyImageName, const std::string& text);

    // S4: how many replies a story received (for its owner's insights).
    int countStoryReplies(int storyId) const;

    // --- M4: reactions and unsend ---
    // One reaction per person (the same again = taken back). The sender is
    // notified about a new or changed reaction from the other person.
    ReactionSet::Change reactToMessage(int chatId, int messageId, int accountId, ReactionSet::Kind kind);
    // Only the sender may unsend; both people then see "Message unsent".
    void unsendMessage(int chatId, int messageId, int byAccountId);

    // M3: the viewer opened the chat (their incoming messages are seen) /
    // signed in (messages waiting for them are delivered).
    void markChatSeen(int chatId, int viewerId);
    void markDeliveredFor(int viewerId);

    // M6: sends bot replies whose time has come.
    void update(const Time& now);

    bool usesImage(const std::string& imageName) const override;
    void onEvent(const InteractionEvent& event) override;

private:
    // True if a chat from "fromId" to "toId" must start as a request.
    bool needsRequest(int fromId, int toId) const;
    // Reports why "senderId" may not write in this chat (or nothing).
    void checkCanSend(const Chat& chat, int senderId) const;
    // Adds a checked message, then afterSending().
    void deliver(Chat& chat, Message* message, int senderId, const std::string& preview);
    void afterSending(Chat& chat, int senderId, const std::string& preview);
    // Deletes chat number "index" with its messages, and the pictures that
    // nothing else uses any more.
    void deleteChatAt(std::size_t index);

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
