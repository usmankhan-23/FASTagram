#pragma once

#include "models/Message.h"

// S4: a text reply to someone's story, sent into the normal chat between
// the two people (no separate messaging system).
//
// It remembers WHICH story was answered: the story's Id, its owner and its
// picture's name. While the story is still available the bubble shows that
// picture above the text; after the story expires or is deleted the bubble
// says "Story unavailable" but the reply text stays.
//
// usesImage() is deliberately false: a reply must not keep an expired
// story's picture file alive (only stories and highlights do that).
class StoryReplyMessage : public Message
{
public:
    // Reports a validation error (ErrorState) for an empty or too long text.
    StoryReplyMessage(int chatId, int senderId, int storyId, int storyOwnerId,
                      const std::string& storyImageName, const std::string& text);
    StoryReplyMessage();

    std::uint8_t getTypeTag() const override;
    int getStoryId() const;
    int getStoryOwnerId() const;
    std::string getStoryImageName() const;
    std::string getText() const;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

protected:
    void paintContent(MessagePainter& painter) const override;
    std::string getContentPreview() const override;
    void clearContent() override;

private:
    int storyId;
    int storyOwnerId;
    std::string storyImageName;
    std::string text;
};
