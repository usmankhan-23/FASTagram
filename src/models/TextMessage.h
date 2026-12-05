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

    std::string getText() const;   // "" once unsent

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

protected:
    void paintContent(MessagePainter& painter) const override;
    std::string getContentPreview() const override;
    void clearContent() override;

private:
    std::string text;
};
