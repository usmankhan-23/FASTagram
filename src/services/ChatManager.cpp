#include "services/ChatManager.h"

#include <fstream>

#include "core/ErrorState.h"
#include "models/PhotoMessage.h"
#include "models/VideoMessage.h"
#include "models/SharedPostMessage.h"
#include "models/StoryReplyMessage.h"
#include "models/TextMessage.h"
#include "services/MessageFactory.h"

ChatManager::ChatManager(EventHub& eventHub, const UserManager& userManager, ImageStore& imageStore)
    : events(eventHub),
      users(userManager),
      images(imageStore),
      messagesChanged(false)
{
}

ChatManager::~ChatManager()
{
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        delete chats[i];   // each chat deletes its messages
    }
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

// The record layout is a class-wide setting while loading; this puts it back
// to the current layout whichever way loadMessages() ends.
static void finishLoading()
{
    Chat::setLoadingVersion(ChatManager::MESSAGES_FILE_VERSION);
    Message::setLoadingVersion(ChatManager::MESSAGES_FILE_VERSION);
}

bool ChatManager::loadMessages(const FileManager& files)
{
    bool fileFound = files.fileExists("messages.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("messages.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open messages.dat.");
        return false;
    }
    std::int32_t version = 0;
    int count = files.readHeader(in, MESSAGES_FILE_VERSION, version);
    if (ErrorState::hasError())
    {
        return false;
    }
    // Every chat and message reads its record in the layout of this file.
    Chat::setLoadingVersion(version);
    Message::setLoadingVersion(version);

    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (ErrorState::hasError())
        {
            finishLoading();
            return false;
        }
        if (tag == Chat::TAG_CHAT)
        {
            Chat* chat = new Chat();
            files.readRecordInto(bytes, *chat, "messages.dat");
            if (ErrorState::hasError())
            {
                delete chat;   // do not leak the half-read object
                finishLoading();
                return false;
            }
            chats.push_back(chat);
            continue;
        }
        Message* message = MessageFactory::createEmpty(tag);
        if (message == nullptr)
        {
            finishLoading();
            return false;   // unknown tag: the factory reported it
        }
        files.readRecordInto(bytes, *message, "messages.dat");
        if (ErrorState::hasError())
        {
            delete message;
            finishLoading();
            return false;
        }
        Chat* chat = findChat(message->getChatId());
        if (chat == nullptr)
        {
            delete message;   // its chat is gone
            messagesChanged = true;
        }
        else
        {
            chat->addMessage(message);
        }
    }
    finishLoading();

    // An older file is rewritten in the current layout at the next save
    // (a controlled migration: nothing in it changes except the layout).
    if (version < MESSAGES_FILE_VERSION)
    {
        messagesChanged = true;
    }
    return true;
}

void ChatManager::saveMessages(const FileManager& files)
{
    int recordCount = static_cast<int>(chats.size());
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        recordCount += static_cast<int>(chats[i]->getMessages().size());
    }

    std::ofstream out(files.getTempFilePath("messages.dat"), std::ios::binary);
    files.writeHeader(out, recordCount, MESSAGES_FILE_VERSION);
    // All chats first, so every message's chat exists when it is loaded.
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        files.writeRecord(out, Chat::TAG_CHAT, *chats[i]);
    }
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        const DynamicArray<Message*>& messages = chats[i]->getMessages();
        for (std::size_t m = 0; m < messages.size(); m++)
        {
            files.writeRecord(out, messages[m]->getTypeTag(), *messages[m]);
        }
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write messages.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a record could not be written: keep the old file
    }
    files.replaceWithTempFile("messages.dat");
    if (ErrorState::hasError())
    {
        return;
    }
    messagesChanged = false;
}

bool ChatManager::haveMessagesChanged() const
{
    return messagesChanged;
}

// ---------------------------------------------------------------------------
// Chats
// ---------------------------------------------------------------------------

DynamicArray<Chat*> ChatManager::getChatsFor(int viewerId) const
{
    DynamicArray<Chat*> list;
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        Chat* chat = chats[i];
        int partner = chat->getPartnerOf(viewerId);
        if (chat->involves(viewerId) && !chat->isRequestTo(viewerId) &&
            users.findAccount(partner) != nullptr && !users.isBlockedEitherWay(viewerId, partner))
        {
            list.push_back(chat);
        }
    }

    // Most recent conversation first (insertion sort on the last message time).
    for (std::size_t i = 1; i < list.size(); i++)
    {
        Chat* current = list[i];
        std::size_t j = i;
        while (j > 0)
        {
            const Message* mine = current->getLastMessage();
            const Message* before = list[j - 1]->getLastMessage();
            Time myTime;
            Time beforeTime;
            if (mine != nullptr) myTime = mine->getSentAt();
            if (before != nullptr) beforeTime = before->getSentAt();
            if (!(myTime > beforeTime))
            {
                break;
            }
            list[j] = list[j - 1];
            j--;
        }
        list[j] = current;
    }
    return list;
}

Chat* ChatManager::findChat(int chatId) const
{
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        if (chats[i]->getId() == chatId)
        {
            return chats[i];
        }
    }
    return nullptr;
}

bool ChatManager::needsRequest(int fromId, int toId) const
{
    Account* from = users.findAccount(fromId);
    Account* to = users.findAccount(toId);
    if (from == nullptr || to == nullptr)
    {
        return false;
    }
    // The practice bot (M6) always answers; it never needs a request.
    if (from->repliesAutomatically() || to->repliesAutomatically())
    {
        return false;
    }
    // M5: only people the recipient follows land straight in their chats.
    return !users.isFollowing(toId, fromId);
}

Chat* ChatManager::openChat(int viewerId, int partnerId)
{
    if (users.isBlockedEitherWay(viewerId, partnerId))
    {
        ErrorState::report(ErrorState::VALIDATION, "You cannot message this account.");
        return nullptr;
    }
    if (viewerId == partnerId || users.findAccount(partnerId) == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "You cannot message this account.");
        return nullptr;
    }
    // Never a second chat between the same two people.
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        if (chats[i]->involves(viewerId) && chats[i]->involves(partnerId))
        {
            return chats[i];
        }
    }
    Chat* chat = new Chat(viewerId, partnerId);
    if (needsRequest(viewerId, partnerId))
    {
        chat->startAsRequestFrom(viewerId);   // M5
    }
    chats.push_back(chat);
    messagesChanged = true;
    return chat;
}

int ChatManager::countUnreadChats(int viewerId) const
{
    DynamicArray<Chat*> list = getChatsFor(viewerId);
    int count = 0;
    for (std::size_t i = 0; i < list.size(); i++)
    {
        if (list[i]->countUnreadFor(viewerId) > 0)
        {
            count++;
        }
    }
    return count;
}

void ChatManager::deleteChatAt(std::size_t index)
{
    // Remember the photo messages' pictures before deleting the chat.
    DynamicArray<std::string> pictures;
    const DynamicArray<Message*>& messages = chats[index]->getMessages();
    for (std::size_t m = 0; m < messages.size(); m++)
    {
        if (!messages[m]->getImageName().empty())
        {
            pictures.push_back(messages[m]->getImageName());
        }
        if (!messages[m]->getVideoName().empty())
        {
            pictures.push_back(messages[m]->getVideoName());   // B1: its video file too
        }
    }
    delete chats[index];
    chats.erase(chats.begin() + index);
    messagesChanged = true;
    // Their picture files are deleted if nothing else uses them now.
    for (std::size_t i = 0; i < pictures.size(); i++)
    {
        images.deleteIfUnused(pictures[i]);
    }
}

// ---------------------------------------------------------------------------
// M5: message requests
// ---------------------------------------------------------------------------

DynamicArray<Chat*> ChatManager::getRequestsFor(int viewerId) const
{
    DynamicArray<Chat*> list;
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        Chat* chat = chats[i];
        int partner = chat->getPartnerOf(viewerId);
        if (chat->isRequestTo(viewerId) && !chat->getMessages().empty() &&
            users.findAccount(partner) != nullptr && !users.isBlockedEitherWay(viewerId, partner))
        {
            list.push_back(chat);
        }
    }
    return list;
}

int ChatManager::countRequests(int viewerId) const
{
    return static_cast<int>(getRequestsFor(viewerId).size());
}

void ChatManager::acceptRequest(int chatId, int viewerId)
{
    Chat* chat = findChat(chatId);
    if (chat == nullptr || !chat->isRequestTo(viewerId))
    {
        ErrorState::report(ErrorState::VALIDATION, "This message request is no longer open.");
        return;
    }
    int requester = chat->getRequestFromId();
    chat->acceptRequest();   // the same chat becomes a normal conversation
    messagesChanged = true;
    events.publish(InteractionEvent(InteractionEvent::MESSAGE_REQUEST_ACCEPTED, viewerId, requester, -1, ""));
}

void ChatManager::declineRequest(int chatId, int viewerId)
{
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        if (chats[i]->getId() != chatId)
        {
            continue;
        }
        if (!chats[i]->isRequestTo(viewerId))
        {
            break;
        }
        int requester = chats[i]->getRequestFromId();
        deleteChatAt(i);
        events.publish(InteractionEvent(InteractionEvent::MESSAGE_REQUEST_DECLINED, viewerId, requester, -1, ""));
        return;
    }
    ErrorState::report(ErrorState::VALIDATION, "This message request is no longer open.");
}

// ---------------------------------------------------------------------------
// Sending
// ---------------------------------------------------------------------------

void ChatManager::checkCanSend(const Chat& chat, int senderId) const
{
    int partner = chat.getPartnerOf(senderId);
    if (!chat.involves(senderId) || users.findAccount(partner) == nullptr ||
        users.isBlockedEitherWay(senderId, partner))
    {
        ErrorState::report(ErrorState::VALIDATION, "You cannot message this account.");
        return;
    }
    if (chat.isRequestTo(senderId))
    {
        ErrorState::report(ErrorState::VALIDATION, "Accept the message request first.");
    }
}

void ChatManager::deliver(Chat& chat, Message* message, int senderId, const std::string& preview)
{
    if (ErrorState::hasError())
    {
        delete message;   // the message broke a rule: not sent
        return;
    }
    chat.addMessage(message);   // the chat owns it from now on
    afterSending(chat, senderId, preview);
}

void ChatManager::sendText(int chatId, int senderId, const std::string& text)
{
    Chat* chat = findChat(chatId);
    if (chat == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This chat no longer exists.");
        return;
    }
    checkCanSend(*chat, senderId);
    if (ErrorState::hasError())
    {
        return;
    }
    deliver(*chat, new TextMessage(chatId, senderId, text), senderId, text);
}

void ChatManager::sendPhoto(int chatId, int senderId, const std::string& imageName)
{
    Chat* chat = findChat(chatId);
    if (chat == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This chat no longer exists.");
        return;
    }
    checkCanSend(*chat, senderId);
    if (ErrorState::hasError())
    {
        return;
    }
    deliver(*chat, new PhotoMessage(chatId, senderId, imageName), senderId, "");
}

void ChatManager::sendVideo(int chatId, int senderId, const VideoClip& video)
{
    Chat* chat = findChat(chatId);
    if (chat == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This chat no longer exists.");
        return;
    }
    checkCanSend(*chat, senderId);
    if (ErrorState::hasError())
    {
        return;
    }
    deliver(*chat, new VideoMessage(chatId, senderId, video), senderId, "");
}

Chat* ChatManager::sharePost(int senderId, int recipientId, int postId)
{
    Chat* chat = openChat(senderId, recipientId);
    if (chat == nullptr)
    {
        return nullptr;   // blocked: openChat reported it
    }
    checkCanSend(*chat, senderId);
    if (ErrorState::hasError())
    {
        return nullptr;
    }
    deliver(*chat, new SharedPostMessage(chat->getId(), senderId, postId), senderId, "");
    if (ErrorState::hasError())
    {
        return nullptr;
    }
    events.publish(InteractionEvent(InteractionEvent::POST_SHARED, senderId, recipientId, postId, ""));
    return chat;
}

Chat* ChatManager::sendStoryReply(int senderId, int storyOwnerId, int storyId,
                                  const std::string& storyImageName, const std::string& text)
{
    if (senderId == storyOwnerId)
    {
        ErrorState::report(ErrorState::VALIDATION, "You cannot reply to your own story.");
        return nullptr;
    }
    Chat* chat = openChat(senderId, storyOwnerId);
    if (chat == nullptr)
    {
        return nullptr;
    }
    checkCanSend(*chat, senderId);
    if (ErrorState::hasError())
    {
        return nullptr;
    }
    deliver(*chat, new StoryReplyMessage(chat->getId(), senderId, storyId, storyOwnerId, storyImageName, text),
            senderId, text);
    if (ErrorState::hasError())
    {
        return nullptr;
    }
    events.publish(InteractionEvent(InteractionEvent::STORY_REPLIED, senderId, storyOwnerId, -1, ""));
    return chat;
}

void ChatManager::afterSending(Chat& chat, int senderId, const std::string& preview)
{
    messagesChanged = true;
    int partnerId = chat.getPartnerOf(senderId);
    events.publish(InteractionEvent(InteractionEvent::MESSAGE_SENT, senderId, partnerId, -1, ""));

    // M5: the first message of a request tells the other person once.
    if (chat.isRequest() && chat.getMessages().size() == 1)
    {
        events.publish(InteractionEvent(InteractionEvent::MESSAGE_REQUESTED, senderId, partnerId, -1, ""));
    }

    // M6: the bot "receives" the message at once and plans an answer.
    Account* partner = users.findAccount(partnerId);
    if (partner != nullptr && partner->repliesAutomatically())
    {
        chat.markDeliveredTo(partnerId);
        replyChatIds.push_back(chat.getId());
        replyBotIds.push_back(partnerId);
        replyTexts.push_back(partner->makeReply(preview));
        replyDueSeconds.push_back(Time::now().getSeconds() + BOT_DELAY_SECONDS);
    }
}

int ChatManager::countStoryReplies(int storyId) const
{
    int count = 0;
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        const DynamicArray<Message*>& messages = chats[i]->getMessages();
        for (std::size_t m = 0; m < messages.size(); m++)
        {
            if (messages[m]->getTypeTag() != Message::TAG_STORY_REPLY || messages[m]->isUnsent())
            {
                continue;
            }
            const StoryReplyMessage* reply = static_cast<const StoryReplyMessage*>(messages[m]);
            if (reply->getStoryId() == storyId)
            {
                count++;
            }
        }
    }
    return count;
}

// ---------------------------------------------------------------------------
// M4: reactions and unsend
// ---------------------------------------------------------------------------

ReactionSet::Change ChatManager::reactToMessage(int chatId, int messageId, int accountId, ReactionSet::Kind kind)
{
    Chat* chat = findChat(chatId);
    Message* message = chat == nullptr ? nullptr : chat->findMessage(messageId);
    if (message == nullptr || message->isUnsent())
    {
        ErrorState::report(ErrorState::VALIDATION, "This message is no longer available.");
        return ReactionSet::REMOVED;
    }
    checkCanSend(*chat, accountId);   // same rule: in the chat, no block, no open request to answer
    if (ErrorState::hasError())
    {
        return ReactionSet::REMOVED;
    }
    if (!ReactionSet::isValidKind(kind))
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a reaction.");
        return ReactionSet::REMOVED;
    }
    ReactionSet::Change change = message->react(accountId, kind);
    messagesChanged = true;
    // Tell the sender about a new or changed reaction from the other person
    // (never about taking one back, never about reacting to yourself).
    if (change != ReactionSet::REMOVED && message->getSenderId() != accountId)
    {
        events.publish(InteractionEvent(InteractionEvent::MESSAGE_REACTED, accountId, message->getSenderId(), -1,
                                        ReactionSet::getName(kind)));
    }
    return change;
}

void ChatManager::unsendMessage(int chatId, int messageId, int byAccountId)
{
    Chat* chat = findChat(chatId);
    Message* message = chat == nullptr ? nullptr : chat->findMessage(messageId);
    if (message == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This message no longer exists.");
        return;
    }
    if (message->getSenderId() != byAccountId)
    {
        ErrorState::report(ErrorState::VALIDATION, "You can only unsend your own messages.");
        return;
    }
    if (message->isUnsent())
    {
        ErrorState::report(ErrorState::VALIDATION, "This message was already unsent.");
        return;
    }
    // The chat is shared by both people, so changing the one message
    // changes it for the recipient too.
    std::string picture = message->getImageName();
    std::string video = message->getVideoName();   // B1
    message->unsend();
    messagesChanged = true;
    if (!picture.empty())
    {
        images.deleteIfUnused(picture);   // only if no post or message uses it
    }
    if (!video.empty())
    {
        images.deleteIfUnused(video);
    }
    events.publish(InteractionEvent(InteractionEvent::MESSAGE_UNSENT, byAccountId,
                                    chat->getPartnerOf(byAccountId), -1, ""));
}

void ChatManager::markChatSeen(int chatId, int viewerId)
{
    Chat* chat = findChat(chatId);
    if (chat != nullptr && chat->countUnreadFor(viewerId) > 0)
    {
        chat->markSeenBy(viewerId);
        messagesChanged = true;
    }
}

void ChatManager::markDeliveredFor(int viewerId)
{
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        if (chats[i]->involves(viewerId))
        {
            chats[i]->markDeliveredTo(viewerId);
            messagesChanged = true;
        }
    }
}

void ChatManager::update(const Time& now)
{
    for (std::size_t i = 0; i < replyChatIds.size();)
    {
        if (now.getSeconds() < replyDueSeconds[i])
        {
            i++;
            continue;
        }
        Chat* chat = findChat(replyChatIds[i]);
        if (chat != nullptr && users.findAccount(replyBotIds[i]) != nullptr)
        {
            chat->markSeenBy(replyBotIds[i]);   // the bot "read" it
            chat->addMessage(new TextMessage(chat->getId(), replyBotIds[i], replyTexts[i]));
            messagesChanged = true;
        }
        replyChatIds.erase(replyChatIds.begin() + i);
        replyBotIds.erase(replyBotIds.begin() + i);
        replyTexts.erase(replyTexts.begin() + i);
        replyDueSeconds.erase(replyDueSeconds.begin() + i);
    }
}

bool ChatManager::usesImage(const std::string& imageName) const
{
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        if (chats[i]->usesImage(imageName))
        {
            return true;
        }
    }
    return false;
}

void ChatManager::onEvent(const InteractionEvent& event)
{
    if (event.getKind() != InteractionEvent::ACCOUNT_DELETED)
    {
        return;
    }
    // Chats go with the account (handbook section 7), and so do its
    // reactions on other people's messages.
    int accountId = event.getActorId();
    for (std::size_t i = 0; i < chats.size();)
    {
        if (chats[i]->involves(accountId))
        {
            deleteChatAt(i);
        }
        else
        {
            const DynamicArray<Message*>& messages = chats[i]->getMessages();
            for (std::size_t m = 0; m < messages.size(); m++)
            {
                messages[m]->removeReactionOf(accountId);
            }
            i++;
        }
    }
    messagesChanged = true;
}
