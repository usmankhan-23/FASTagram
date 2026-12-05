#include "services/ChatManager.h"

#include <fstream>

#include "core/ErrorState.h"
#include "models/PhotoMessage.h"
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
    int count = files.readHeader(in);
    if (ErrorState::hasError())
    {
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (ErrorState::hasError())
        {
            return false;
        }

        if (tag == Chat::TAG_CHAT)
        {
            Chat* chat = new Chat();
            files.readRecordInto(bytes, *chat, "messages.dat");
            if (ErrorState::hasError())
            {
                delete chat;   // do not leak the half-read object
                return false;
            }
            chats.push_back(chat);
            continue;
        }

        Message* message = MessageFactory::createEmpty(tag);
        if (message == nullptr)
        {
            return false;   // unknown tag: the factory reported it
        }
        files.readRecordInto(bytes, *message, "messages.dat");
        if (ErrorState::hasError())
        {
            delete message;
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
    files.writeHeader(out, recordCount);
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
        if (chat->involves(viewerId) && users.findAccount(partner) != nullptr &&
            !users.isBlockedEitherWay(viewerId, partner))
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

Chat* ChatManager::openChat(int viewerId, int partnerId)
{
    if (users.isBlockedEitherWay(viewerId, partnerId))
    {
        ErrorState::report(ErrorState::VALIDATION, "You cannot message this account.");
        return nullptr;
    }
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        if (chats[i]->involves(viewerId) && chats[i]->involves(partnerId))
        {
            return chats[i];
        }
    }
    Chat* chat = new Chat(viewerId, partnerId);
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

// ---------------------------------------------------------------------------
// Sending
// ---------------------------------------------------------------------------

void ChatManager::sendText(int chatId, int senderId, const std::string& text)
{
    Chat* chat = findChat(chatId);
    if (chat == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This chat no longer exists.");
        return;
    }
    TextMessage* message = new TextMessage(chatId, senderId, text);   // may report a broken rule
    if (ErrorState::hasError())
    {
        delete message;   // not sent
        return;
    }
    chat->addMessage(message);
    afterSending(*chat, senderId, text);
}

void ChatManager::sendPhoto(int chatId, int senderId, const std::string& imageName)
{
    Chat* chat = findChat(chatId);
    if (chat == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This chat no longer exists.");
        return;
    }
    PhotoMessage* message = new PhotoMessage(chatId, senderId, imageName);
    if (ErrorState::hasError())
    {
        delete message;   // not sent
        return;
    }
    chat->addMessage(message);
    afterSending(*chat, senderId, "");
}

void ChatManager::afterSending(Chat& chat, int senderId, const std::string& preview)
{
    messagesChanged = true;
    int partnerId = chat.getPartnerOf(senderId);
    events.publish(InteractionEvent(InteractionEvent::MESSAGE_SENT, senderId, partnerId, -1, ""));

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
    // Chats go with the account (handbook section 7).
    DynamicArray<std::string> pictures;
    for (std::size_t i = 0; i < chats.size();)
    {
        if (chats[i]->involves(event.getActorId()))
        {
            // Remember the photo messages' pictures before deleting the chat.
            const DynamicArray<Message*>& messages = chats[i]->getMessages();
            for (std::size_t m = 0; m < messages.size(); m++)
            {
                if (!messages[m]->getImageName().empty())
                {
                    pictures.push_back(messages[m]->getImageName());
                }
            }
            delete chats[i];
            chats.erase(chats.begin() + i);
            messagesChanged = true;
        }
        else
        {
            i++;
        }
    }
    // Their picture files are deleted if nothing else uses them now.
    for (std::size_t i = 0; i < pictures.size(); i++)
    {
        images.deleteIfUnused(pictures[i]);
    }
}
