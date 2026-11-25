#include "services/ChatManager.h"

#include <fstream>

#include "core/FileException.h"
#include "core/ValidationException.h"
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
    if (!files.fileExists("messages.dat"))
    {
        return false;
    }
    std::ifstream in(files.getFilePath("messages.dat"), std::ios::binary);
    if (!in)
    {
        throw FileException("Could not open messages.dat.");
    }
    int count = files.readHeader(in);
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);

        if (tag == Chat::TAG_CHAT)
        {
            Chat* chat = new Chat();
            try
            {
                files.readRecordInto(bytes, *chat, "messages.dat");
            }
            catch (const FileException&)
            {
                delete chat;
                throw;
            }
            chats.push_back(chat);
            continue;
        }

        Message* message = MessageFactory::createEmpty(tag);
        try
        {
            files.readRecordInto(bytes, *message, "messages.dat");
        }
        catch (const FileException&)
        {
            delete message;
            throw;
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
        const std::vector<Message*>& messages = chats[i]->getMessages();
        for (std::size_t m = 0; m < messages.size(); m++)
        {
            files.writeRecord(out, messages[m]->getTypeTag(), *messages[m]);
        }
    }
    out.close();
    if (!out)
    {
        throw FileException("Could not write messages.dat.");
    }
    files.replaceWithTempFile("messages.dat");
    messagesChanged = false;
}

bool ChatManager::haveMessagesChanged() const
{
    return messagesChanged;
}

// ---------------------------------------------------------------------------
// Chats
// ---------------------------------------------------------------------------

std::vector<Chat*> ChatManager::getChatsFor(int viewerId) const
{
    std::vector<Chat*> list;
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
        throw ValidationException("You cannot message this account.");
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
    std::vector<Chat*> list = getChatsFor(viewerId);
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
        throw ValidationException("This chat no longer exists.");
    }
    TextMessage* message = new TextMessage(chatId, senderId, text);   // may throw
    chat->addMessage(message);
    afterSending(*chat, senderId, text);
}

void ChatManager::sendPhoto(int chatId, int senderId, const std::string& imageName)
{
    Chat* chat = findChat(chatId);
    if (chat == nullptr)
    {
        throw ValidationException("This chat no longer exists.");
    }
    PhotoMessage* message = new PhotoMessage(chatId, senderId, imageName);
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
    std::vector<std::string> pictures;
    for (std::size_t i = 0; i < chats.size();)
    {
        if (chats[i]->involves(event.getActorId()))
        {
            // Remember the photo messages' pictures before deleting the chat.
            const std::vector<Message*>& messages = chats[i]->getMessages();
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
