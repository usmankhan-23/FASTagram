#include "models/Message.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Message::nextId = 1;

Message::Message(int chat, int sender)
    : id(0),
      chatId(chat),
      senderId(sender),
      sentAt(Time::now())
{
    // The derived class calls takeNextId() after its own checks.
}

void Message::takeNextId()
{
    id = nextId;
    nextId++;
}

Message::Message()
    : id(0),
      chatId(0),
      senderId(0),
      sentAt(Time::now())
{
}

Message::~Message()
{
}

bool Message::usesImage(const std::string& imageName) const
{
    (void)imageName;
    return false;
}

std::string Message::getImageName() const
{
    return "";
}

int Message::getId() const
{
    return id;
}

int Message::getChatId() const
{
    return chatId;
}

int Message::getSenderId() const
{
    return senderId;
}

Time Message::getSentAt() const
{
    return sentAt;
}

const DeliveryStatus& Message::getStatus() const
{
    return status;
}

void Message::markDelivered()
{
    status.markDelivered();
}

void Message::markSeen()
{
    status.markSeen();
}

// Layout: Id, chat Id, sender Id, time, status; the kind adds its own part.
void Message::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, chatId);
    BinaryIO::writeInt32(out, senderId);
    BinaryIO::writeInt64(out, sentAt.getSeconds());
    BinaryIO::writeUInt8(out, status.toNumber());
}

void Message::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    chatId = BinaryIO::readInt32(in);
    senderId = BinaryIO::readInt32(in);
    sentAt = Time(BinaryIO::readInt64(in));
    status = DeliveryStatus::fromNumber(BinaryIO::readUInt8(in));
    if (id <= 0 || chatId <= 0 || senderId <= 0)
    {
        ErrorState::report(ErrorState::FILE, "messages.dat: a message record is damaged.");
        return;
    }
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int Message::getNextId()
{
    return nextId;
}

void Message::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
