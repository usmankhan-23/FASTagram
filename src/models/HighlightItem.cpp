#include "models/HighlightItem.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

HighlightItem::HighlightItem()
    : storyId(0),
      createdAt(Time(0))
{
}

HighlightItem::HighlightItem(int story, const std::string& picture, const Time& created)
    : storyId(story),
      imageName(picture),
      createdAt(created)
{
}

int HighlightItem::getStoryId() const
{
    return storyId;
}

std::string HighlightItem::getImageName() const
{
    return imageName;
}

Time HighlightItem::getCreatedAt() const
{
    return createdAt;
}

void HighlightItem::writeTo(std::ostream& out) const
{
    BinaryIO::writeInt32(out, storyId);
    BinaryIO::writeString(out, imageName);
    BinaryIO::writeInt64(out, createdAt.getSeconds());
}

void HighlightItem::readFrom(std::istream& in)
{
    storyId = BinaryIO::readInt32(in);
    imageName = BinaryIO::readString(in);
    createdAt = Time(BinaryIO::readInt64(in));
    if (ErrorState::hasError())
    {
        return;
    }
    if (storyId <= 0 || imageName.empty())
    {
        ErrorState::report(ErrorState::FILE, "stories.dat: a highlight item is damaged.");
    }
}
