#include "models/PhotoMessage.h"

#include "core/BinaryIO.h"
#include "core/FileException.h"
#include "core/ValidationException.h"

PhotoMessage::PhotoMessage(int chatId, int senderId, const std::string& picture)
    : Message(chatId, senderId),
      imageName(picture)
{
    if (picture.empty())
    {
        throw ValidationException("Pick a picture first.");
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

void PhotoMessage::paint(MessagePainter& painter) const
{
    painter.paintPicture(imageName);
}

std::string PhotoMessage::getPreviewText() const
{
    return "Photo";
}

bool PhotoMessage::usesImage(const std::string& name) const
{
    return imageName == name;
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
    imageName = BinaryIO::readString(in);
    if (imageName.empty())
    {
        throw FileException("messages.dat: a photo message has no picture.");
    }
}
