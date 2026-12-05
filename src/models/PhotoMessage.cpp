#include "models/PhotoMessage.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

PhotoMessage::PhotoMessage(int chatId, int senderId, const std::string& picture)
    : Message(chatId, senderId),
      imageName(picture)
{
    if (picture.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Pick a picture first.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a check failed: no Id is used up
    }
    takeNextId();   // all checks passed
}

PhotoMessage::PhotoMessage()
    : Message()
{
}

std::uint8_t PhotoMessage::getTypeTag() const
{
    return TAG_PHOTO;
}

void PhotoMessage::paintContent(MessagePainter& painter) const
{
    painter.paintPicture(imageName);
}

std::string PhotoMessage::getContentPreview() const
{
    return "Photo";
}

void PhotoMessage::clearContent()
{
    imageName.clear();
}

bool PhotoMessage::usesImage(const std::string& name) const
{
    return !imageName.empty() && imageName == name;
}

std::string PhotoMessage::getImageName() const
{
    return imageName;
}

void PhotoMessage::write(std::ostream& out) const
{
    Message::write(out);
    BinaryIO::writeString(out, imageName);
}

void PhotoMessage::read(std::istream& in)
{
    Message::read(in);
    if (ErrorState::hasError())
    {
        return;
    }
    imageName = BinaryIO::readString(in);
    // Only an unsent photo message may have lost its picture.
    if (imageName.empty() && !isUnsent())
    {
        ErrorState::report(ErrorState::FILE, "messages.dat: a photo message has no picture.");
        return;
    }
}
