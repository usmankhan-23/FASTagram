#include "models/Message.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Message::nextId = 1;
int Message::loadingVersion = Message::RECORD_VERSION;

Message::Message(int chat, int sender)
    : id(0),
      chatId(chat),
      senderId(sender),
      sentAt(Time::now()),
      unsent(false)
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
      sentAt(Time::now()),
      unsent(false)
{
}

Message::~Message()
{
}

void Message::paint(MessagePainter& painter) const
{
    if (unsent)
    {
        painter.paintUnsent();   // the same for every kind
        return;
    }
    paintContent(painter);       // the kind's own drawing (polymorphism)
}

std::string Message::getPreviewText() const
{
    if (unsent)
    {
        return "Message unsent";
    }
    return getContentPreview();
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

std::string Message::getVideoName() const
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

void Message::unsend()
{
    unsent = true;
    reactions.clear();
    clearContent();   // the kind forgets its text / picture / reference
}

bool Message::isUnsent() const
{
    return unsent;
}

ReactionSet::Change Message::react(int accountId, ReactionSet::Kind kind)
{
    return reactions.react(accountId, kind);
}

const ReactionSet& Message::getReactions() const
{
    return reactions;
}

void Message::removeReactionOf(int accountId)
{
    reactions.remove(accountId);
}

// Layout: Id, chat Id, sender Id, time, status, then (version 2) the
// unsent flag and the reactions; the kind adds its own part after that.
void Message::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, chatId);
    BinaryIO::writeInt32(out, senderId);
    BinaryIO::writeInt64(out, sentAt.getSeconds());
    BinaryIO::writeUInt8(out, status.toNumber());
    BinaryIO::writeUInt8(out, unsent ? 1 : 0);
    reactions.writeTo(out);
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

    // A version-1 record (before M4) has no unsent flag and no reactions:
    // such a message was never unsent and has no reactions.
    unsent = false;
    reactions.clear();
    if (loadingVersion >= 2)
    {
        std::uint8_t flag = BinaryIO::readUInt8(in);
        if (ErrorState::hasError())
        {
            return;
        }
        if (flag > 1)
        {
            ErrorState::report(ErrorState::FILE, "messages.dat: a message record is damaged.");
            return;
        }
        unsent = flag == 1;
        reactions.readFrom(in, "messages.dat");
        if (ErrorState::hasError())
        {
            return;
        }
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

void Message::setLoadingVersion(int version)
{
    loadingVersion = version;
}
