#include "models/VideoMessage.h"

#include "core/ErrorState.h"

VideoMessage::VideoMessage(int chatId, int senderId, const VideoClip& videoClip)
    : Message(chatId, senderId),
      clip(videoClip)
{
    if (videoClip.isEmpty() || videoClip.getThumbnailName().empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a video first.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a check failed: no Id is used up
    }
    takeNextId();   // all checks passed
}

VideoMessage::VideoMessage()
    : Message()
{
}

std::uint8_t VideoMessage::getTypeTag() const
{
    return TAG_VIDEO;
}

void VideoMessage::paintContent(MessagePainter& painter) const
{
    painter.paintVideo(clip);
}

std::string VideoMessage::getContentPreview() const
{
    return "Video " + clip.getDurationLabel();
}

void VideoMessage::clearContent()
{
    clip = VideoClip();
}

bool VideoMessage::usesImage(const std::string& fileName) const
{
    return clip.usesFile(fileName);
}

std::string VideoMessage::getImageName() const
{
    return clip.getThumbnailName();
}

std::string VideoMessage::getVideoName() const
{
    return clip.getVideoName();
}

void VideoMessage::write(std::ostream& out) const
{
    Message::write(out);
    clip.write(out);
}

void VideoMessage::read(std::istream& in)
{
    Message::read(in);
    if (ErrorState::hasError())
    {
        return;
    }
    clip.read(in);
    if (ErrorState::hasError())
    {
        return;
    }
    // Only an unsent video message may have lost its video.
    if (clip.isEmpty() && !isUnsent())
    {
        ErrorState::report(ErrorState::FILE, "messages.dat: a video message has no video.");
    }
}
