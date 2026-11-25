#include "models/NoticePost.h"

#include "core/BinaryIO.h"
#include "core/FileException.h"
#include "core/ValidationException.h"

NoticePost::NoticePost(int authorId, const std::string& noticeTitle, const std::string& body)
    : Post(authorId, NO_GROUP, body),
      title(noticeTitle)
{
    if (noticeTitle.empty())
    {
        throw ValidationException("A notice needs a title.");
    }
    if (body.empty())
    {
        throw ValidationException("Write the notice text.");
    }
    checkTextLength(noticeTitle, MAX_TITLE_LENGTH, "The title");
    takeNextId();   // all checks passed
}

NoticePost::NoticePost()
    : Post()
{
}

std::uint8_t NoticePost::getTypeTag() const
{
    return TAG_NOTICE;
}

std::string NoticePost::getKindName() const
{
    return "Notice";
}

void NoticePost::paint(PostPainter& painter) const
{
    painter.showNotice(title);
}

bool NoticePost::isPinned() const
{
    return true;
}

std::string NoticePost::getSearchText() const
{
    return title + " " + getCaption();
}

std::string NoticePost::getShortText() const
{
    return "Notice: " + title;
}

std::string NoticePost::getTitle() const
{
    return title;
}

void NoticePost::write(std::ostream& out) const
{
    Post::write(out);
    BinaryIO::writeString(out, title);
}

void NoticePost::read(std::istream& in)
{
    Post::read(in);
    title = BinaryIO::readString(in);
    if (title.empty())
    {
        throw FileException("posts.dat: a notice has no title.");
    }
}
