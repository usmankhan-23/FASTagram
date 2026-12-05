#include "models/TextMessage.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

TextMessage::TextMessage(int chatId, int senderId, const std::string& messageText)
    : Message(chatId, senderId),
      text(messageText)
{
    if (messageText.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Write a message first.");
        return;
    }
    if (static_cast<int>(messageText.size()) > MAX_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Messages are at most 500 characters.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a check failed: no Id is used up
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

void TextMessage::paintContent(MessagePainter& painter) const
{
    painter.paintText(text);
}

std::string TextMessage::getContentPreview() const
{
    return text;
}

void TextMessage::clearContent()
{
    text.clear();   // an unsent text is gone for both people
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
    if (ErrorState::hasError())
    {
        return;
    }
    text = BinaryIO::readString(in);
    // Only an unsent message may have an empty text.
    if (text.empty() && !isUnsent())
    {
        ErrorState::report(ErrorState::FILE, "messages.dat: a text message is empty.");
        return;
    }
}
