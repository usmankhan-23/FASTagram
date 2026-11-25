#pragma once

#include "models/Message.h"

// M2: a message that is one picture (known by its ImageStore name).
class PhotoMessage : public Message
{
public:
    PhotoMessage(int chatId, int senderId, const std::string& imageName);
    PhotoMessage();

    std::uint8_t getTypeTag() const override;
    void paint(MessagePainter& painter) const override;
    std::string getPreviewText() const override;
    bool usesImage(const std::string& imageName) const override;
    std::string getImageName() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string imageName;
};
