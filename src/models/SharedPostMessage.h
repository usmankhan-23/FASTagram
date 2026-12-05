#pragma once

#include "models/Message.h"

// I4: a post shared into a chat.
//
// It stores ONLY the post's Id (records refer to each other by Id, never by
// pointer, and the post is not copied). The chat screen's painter looks the
// post up when drawing: if it was deleted, or the reader may not see it
// (private account, block), the bubble says "Post unavailable" instead.
class SharedPostMessage : public Message
{
public:
    // Reports a validation error (ErrorState) for a missing post Id.
    SharedPostMessage(int chatId, int senderId, int postId);
    SharedPostMessage();

    std::uint8_t getTypeTag() const override;
    int getPostId() const;   // 0 once unsent

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

protected:
    void paintContent(MessagePainter& painter) const override;
    std::string getContentPreview() const override;
    void clearContent() override;

private:
    int postId;
};
