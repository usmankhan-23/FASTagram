#include "models/PhotoPost.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

PhotoPost::PhotoPost(int authorId, int groupId, const std::string& caption,
                     const std::string& picture)
    : Post(authorId, groupId, caption),
      imageName(picture)
{
    if (picture.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Pick a picture first.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a check failed: no Id is used up
    }
    takeNextId();   // all checks passed
}

PhotoPost::PhotoPost()
    : Post()
{
}

std::uint8_t PhotoPost::getTypeTag() const
{
    return TAG_PHOTO;
}

std::string PhotoPost::getKindName() const
{
    return "Photo";
}

void PhotoPost::paint(PostPainter& painter) const
{
    painter.showPicture(imageName);
}

DynamicArray<std::string> PhotoPost::getImageNames() const
{
    DynamicArray<std::string> names;
    names.push_back(imageName);
    return names;
}

std::string PhotoPost::getImageName() const
{
    return imageName;
}

void PhotoPost::write(std::ostream& out) const
{
    Post::write(out);
    BinaryIO::writeString(out, imageName);
}

void PhotoPost::read(std::istream& in)
{
    Post::read(in);
    imageName = BinaryIO::readString(in);
    if (imageName.empty())
    {
        ErrorState::report(ErrorState::FILE, "posts.dat: a photo post has no picture.");
        return;
    }
}
