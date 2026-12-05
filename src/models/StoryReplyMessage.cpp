#include "models/StoryReplyMessage.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"
#include "models/TextMessage.h"

StoryReplyMessage::StoryReplyMessage(int chatId, int senderId, int story, int owner,
                                     const std::string& picture, const std::string& replyText)
    : Message(chatId, senderId),
      storyId(story),
      storyOwnerId(owner),
      storyImageName(picture),
      text(replyText)
{
    if (story <= 0 || owner <= 0 || picture.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "This story is no longer available.");
        return;
    }
    if (replyText.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Write a reply first.");
        return;
    }
    if (static_cast<int>(replyText.size()) > TextMessage::MAX_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Messages are at most 500 characters.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a check failed: no Id is used up
    }
    takeNextId();
}

StoryReplyMessage::StoryReplyMessage()
    : Message(),
      storyId(0),
      storyOwnerId(0)
{
}

std::uint8_t StoryReplyMessage::getTypeTag() const
{
    return TAG_STORY_REPLY;
}

int StoryReplyMessage::getStoryId() const
{
    return storyId;
}

int StoryReplyMessage::getStoryOwnerId() const
{
    return storyOwnerId;
}

std::string StoryReplyMessage::getStoryImageName() const
{
    return storyImageName;
}

std::string StoryReplyMessage::getText() const
{
    return text;
}

void StoryReplyMessage::paintContent(MessagePainter& painter) const
{
    painter.paintStoryReply(storyId, storyOwnerId, storyImageName, text);
}

std::string StoryReplyMessage::getContentPreview() const
{
    return "Replied to a story: " + text;
}

void StoryReplyMessage::clearContent()
{
    text.clear();
    storyImageName.clear();
}

// Layout: the Message part, then story Id, story owner, picture name, text.
void StoryReplyMessage::write(std::ostream& out) const
{
    Message::write(out);
    BinaryIO::writeInt32(out, storyId);
    BinaryIO::writeInt32(out, storyOwnerId);
    BinaryIO::writeString(out, storyImageName);
    BinaryIO::writeString(out, text);
}

void StoryReplyMessage::read(std::istream& in)
{
    Message::read(in);
    if (ErrorState::hasError())
    {
        return;
    }
    storyId = BinaryIO::readInt32(in);
    storyOwnerId = BinaryIO::readInt32(in);
    storyImageName = BinaryIO::readString(in);
    text = BinaryIO::readString(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (storyId <= 0 || storyOwnerId <= 0 ||
        (!isUnsent() && (text.empty() || storyImageName.empty())))
    {
        ErrorState::report(ErrorState::FILE, "messages.dat: a story reply is damaged.");
        return;
    }
}
