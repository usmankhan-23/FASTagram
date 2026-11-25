#include "models/CarouselPost.h"

#include <stdexcept>

#include "core/BinaryIO.h"
#include "core/FileException.h"
#include "core/ValidationException.h"

CarouselPost::CarouselPost(int authorId, int groupId, const std::string& caption,
                           const std::vector<std::string>& imageNames)
    : Post(authorId, groupId, caption),
      pictures(imageNames)
{
    if (static_cast<int>(pictures.size()) < MIN_PICTURES)
    {
        throw ValidationException("A carousel needs at least 2 pictures.");
    }
    if (static_cast<int>(pictures.size()) > MAX_PICTURES)
    {
        throw ValidationException("A carousel has at most 5 pictures.");
    }
    takeNextId();   // all checks passed
}

CarouselPost::CarouselPost()
    : Post()
{
}

std::uint8_t CarouselPost::getTypeTag() const
{
    return TAG_CAROUSEL;
}

std::string CarouselPost::getKindName() const
{
    return "Carousel";
}

void CarouselPost::paint(PostPainter& painter) const
{
    painter.showPictures(pictures);
}

std::vector<std::string> CarouselPost::getImageNames() const
{
    return pictures;
}

int CarouselPost::getPageCount() const
{
    return static_cast<int>(pictures.size());
}

const std::string& CarouselPost::operator[](int index) const
{
    if (index < 0 || index >= getPageCount())
    {
        throw std::out_of_range("A carousel has no picture number " + std::to_string(index) + ".");
    }
    return pictures[index];
}

void CarouselPost::write(std::ostream& out) const
{
    Post::write(out);
    // Count first, then each name.
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(pictures.size()));
    for (std::size_t i = 0; i < pictures.size(); i++)
    {
        BinaryIO::writeString(out, pictures[i]);
    }
}

void CarouselPost::read(std::istream& in)
{
    Post::read(in);
    std::int32_t count = BinaryIO::readInt32(in);
    if (count < MIN_PICTURES || count > MAX_PICTURES)
    {
        throw FileException("posts.dat: a carousel has a damaged picture count.");
    }
    pictures.clear();
    for (std::int32_t i = 0; i < count; i++)
    {
        pictures.push_back(BinaryIO::readString(in));
    }
}
