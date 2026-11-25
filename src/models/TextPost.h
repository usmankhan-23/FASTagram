#pragma once

#include "models/Post.h"

// P2: a short message drawn large on a card. It validates its own length:
// a text post may not be empty and has a lower limit than other captions.
class TextPost : public Post
{
public:
    static const int MAX_TEXT_LENGTH = 280;

    TextPost(int authorId, int groupId, const std::string& text);
    TextPost();

    std::uint8_t getTypeTag() const override;
    std::string getKindName() const override;
    void paint(PostPainter& painter) const override;

    // Overrides the base check with the text post's own rules.
    void setCaption(const std::string& newText) override;

    void read(std::istream& in) override;

private:
    static void checkText(const std::string& text);
};
