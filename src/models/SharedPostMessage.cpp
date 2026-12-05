#include "models/SharedPostMessage.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

SharedPostMessage::SharedPostMessage(int chatId, int senderId, int sharedPostId)
    : Message(chatId, senderId),
      postId(sharedPostId)
{
    if (sharedPostId <= 0)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a post to share.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a check failed: no Id is used up
    }
    takeNextId();
}

SharedPostMessage::SharedPostMessage()
    : Message(),
      postId(0)
{
}

std::uint8_t SharedPostMessage::getTypeTag() const
{
    return TAG_SHARED_POST;
}

int SharedPostMessage::getPostId() const
{
    return postId;
}

void SharedPostMessage::paintContent(MessagePainter& painter) const
{
    painter.paintSharedPost(postId);
}

std::string SharedPostMessage::getContentPreview() const
{
    return "Shared a post";
}

void SharedPostMessage::clearContent()
{
    postId = 0;
}

void SharedPostMessage::write(std::ostream& out) const
{
    Message::write(out);
    BinaryIO::writeInt32(out, postId);
}

void SharedPostMessage::read(std::istream& in)
{
    Message::read(in);
    if (ErrorState::hasError())
    {
        return;
    }
    postId = BinaryIO::readInt32(in);
    if (postId < 0 || (postId == 0 && !isUnsent()))
    {
        ErrorState::report(ErrorState::FILE, "messages.dat: a shared-post message is damaged.");
        return;
    }
}
