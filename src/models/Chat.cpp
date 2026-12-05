#include "models/Chat.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Chat::nextId = 1;

Chat::Chat(int firstAccountId, int secondAccountId)
    : id(nextId),
      firstId(firstAccountId),
      secondId(secondAccountId)
{
    nextId++;
}

Chat::Chat()
    : id(0),
      firstId(0),
      secondId(0)
{
}

Chat::~Chat()
{
    for (std::size_t i = 0; i < messages.size(); i++)
    {
        delete messages[i];
    }
}

int Chat::getId() const
{
    return id;
}

bool Chat::involves(int accountId) const
{
    return firstId == accountId || secondId == accountId;
}

int Chat::getPartnerOf(int accountId) const
{
    if (firstId == accountId)
    {
        return secondId;
    }
    return firstId;
}

void Chat::addMessage(Message* message)
{
    messages.push_back(message);
}

const DynamicArray<Message*>& Chat::getMessages() const
{
    return messages;
}

const Message* Chat::getLastMessage() const
{
    if (messages.empty())
    {
        return nullptr;
    }
    return messages[messages.size() - 1];
}

std::string Chat::getSummaryFor(int viewerId) const
{
    const Message* last = getLastMessage();
    if (last == nullptr)
    {
        return "Say hello!";
    }
    if (last->getSenderId() == viewerId)
    {
        return "You: " + last->getPreviewText();
    }
    return last->getPreviewText();
}

int Chat::countUnreadFor(int viewerId) const
{
    int count = 0;
    for (std::size_t i = 0; i < messages.size(); i++)
    {
        if (messages[i]->getSenderId() != viewerId &&
            messages[i]->getStatus().getState() != DeliveryStatus::SEEN)
        {
            count++;
        }
    }
    return count;
}

void Chat::markSeenBy(int viewerId)
{
    for (std::size_t i = 0; i < messages.size(); i++)
    {
        if (messages[i]->getSenderId() != viewerId)
        {
            messages[i]->markSeen();
        }
    }
}

void Chat::markDeliveredTo(int viewerId)
{
    for (std::size_t i = 0; i < messages.size(); i++)
    {
        if (messages[i]->getSenderId() != viewerId)
        {
            messages[i]->markDelivered();
        }
    }
}

bool Chat::usesImage(const std::string& imageName) const
{
    for (std::size_t i = 0; i < messages.size(); i++)
    {
        if (messages[i]->usesImage(imageName))
        {
            return true;
        }
    }
    return false;
}

void Chat::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, firstId);
    BinaryIO::writeInt32(out, secondId);
}

void Chat::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    firstId = BinaryIO::readInt32(in);
    secondId = BinaryIO::readInt32(in);
    if (id <= 0 || firstId <= 0 || secondId <= 0 || firstId == secondId)
    {
        ErrorState::report(ErrorState::FILE, "messages.dat: a chat record is damaged.");
        return;
    }
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int Chat::getNextId()
{
    return nextId;
}

void Chat::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
