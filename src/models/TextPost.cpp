#include "models/TextPost.h"

#include "core/FileException.h"
#include "core/ValidationException.h"

TextPost::TextPost(int authorId, int groupId, const std::string& text)
    : Post(authorId, groupId, text)
{
    // A virtual function called inside the BASE constructor runs the base
    // version, so the text post's own rule is checked again here.
    checkText(text);
    takeNextId();   // all checks passed
}

TextPost::TextPost()
    : Post()
{
}

void TextPost::checkText(const std::string& text)
{
    if (text.empty())
    {
        throw ValidationException("A text post needs some text.");
    }
    checkTextLength(text, MAX_TEXT_LENGTH, "A text post");
}

std::uint8_t TextPost::getTypeTag() const
{
    return TAG_TEXT;
}

std::string TextPost::getKindName() const
{
    return "Text";
}

void TextPost::paint(PostPainter& painter) const
{
    painter.showLargeText();
}

void TextPost::setCaption(const std::string& newText)
{
    checkText(newText);
    Post::setCaption(newText);
}

void TextPost::read(std::istream& in)
{
    Post::read(in);
    if (getCaption().empty() || static_cast<int>(getCaption().size()) > MAX_TEXT_LENGTH)
    {
        throw FileException("posts.dat: a text post has a damaged text.");
    }
}
