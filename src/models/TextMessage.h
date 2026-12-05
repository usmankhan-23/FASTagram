#pragma once

#include "models/Message.h"

// M2: a message made of text.
class TextMessage : public Message
{
public:
    static const int MAX_LENGTH = 500;

    // Reports a validation error (ErrorState) for an empty or too long text.
    TextMessage(int chatId, int senderId, const std::string& text);
    TextMessage();

    std::uint8_t getTypeTag() const override;
    void paint(MessagePainter& painter) const override;
    std::string getPreviewText() const override;

    std::string getText() const;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string text;
};
