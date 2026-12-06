#pragma once

#include "core/VideoClip.h"
#include "models/Message.h"

// B1: a chat message that is a short video (at most
// ImageStore::MAX_VIDEO_SECONDS). Like a PhotoMessage it keeps only names
// (see VideoClip): the bubble shows the thumbnail with a play mark, and a
// click plays the video full screen.
class VideoMessage : public Message
{
public:
    VideoMessage(int chatId, int senderId, const VideoClip& clip);
    VideoMessage();   // for loading

    std::uint8_t getTypeTag() const override;
    bool usesImage(const std::string& fileName) const override;   // the thumbnail or the video
    std::string getImageName() const override;   // the thumbnail ("" once unsent)
    std::string getVideoName() const override;   // "" once unsent

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

protected:
    void paintContent(MessagePainter& painter) const override;
    std::string getContentPreview() const override;
    // Forgets the clip; the ChatManager then lets the ImageStore delete the
    // files if nothing else uses them.
    void clearContent() override;

private:
    VideoClip clip;
};
