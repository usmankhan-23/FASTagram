#include "models/TextMessage.h"

#include "core/BinaryIO.h"
#include "core/FileException.h"
#include "core/ValidationException.h"

TextMessage::TextMessage(int chatId, int senderId, const std::string& messageText)
    : Message(chatId, senderId),
      text(messageText)
{
    if (messageText.empty())
    {
        throw ValidationException("Write a message first.");
    }
    if (static_cast<int>(messageText.size()) > MAX_LENGTH)
    {
        throw ValidationException("Messages are at most 500 characters.");
    }
    takeNextId();   // all checks passed
}

TextMessage::TextMessage()
    : Message()
{
}

std::uint8_t TextMessage::getTypeTag() const
{
    return TAG_TEXT;
}

void TextMessage::paint(MessagePainter& painter) const
{
    painter.paintText(text);
}

std::string TextMessage::getPreviewText() const
{
    return text;
}

std::string TextMessage::getText() const
{
    return text;
}

void TextMessage::write(std::ostream& out) const
{
    Message::write(out);
    BinaryIO::writeString(out, text);
}

void TextMessage::read(std::istream& in)
{
    Message::read(in);
    text = BinaryIO::readString(in);
    if (text.empty())
    {
        throw FileException("messages.dat: a text message is empty.");
    }
}
