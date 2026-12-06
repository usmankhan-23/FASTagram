#include "models/Highlight.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Highlight::nextId = 1;

Highlight::Highlight(int owner, const std::string& newTitle, const HighlightItem& firstItem)
    : id(0),
      ownerId(owner)
{
    checkTitle(newTitle);
    if (ErrorState::hasError())
    {
        return;
    }
    if (owner <= 0 || firstItem.getStoryId() <= 0 || firstItem.getImageName().empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose at least one story for the highlight.");
        return;
    }
    title = newTitle;
    items.push_back(firstItem);
    coverImageName = firstItem.getImageName();
    id = nextId;   // every check passed
    nextId++;
}

Highlight::Highlight()
    : id(0),
      ownerId(0)
{
}

void Highlight::checkTitle(const std::string& text)
{
    if (text.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Give the highlight a title.");
        return;
    }
    if (static_cast<int>(text.size()) > MAX_TITLE)
    {
        ErrorState::report(ErrorState::VALIDATION, "Highlight titles are at most 20 characters.");
        return;
    }
    // A title of spaces only would look empty on the profile.
    bool onlySpaces = true;
    for (std::size_t i = 0; i < text.size(); i++)
    {
        if (text[i] != ' ')
        {
            onlySpaces = false;
        }
    }
    if (onlySpaces)
    {
        ErrorState::report(ErrorState::VALIDATION, "Give the highlight a title.");
    }
}

int Highlight::getId() const
{
    return id;
}

int Highlight::getOwnerId() const
{
    return ownerId;
}

std::string Highlight::getTitle() const
{
    return title;
}

std::string Highlight::getCoverImageName() const
{
    return coverImageName;
}

const DynamicArray<HighlightItem>& Highlight::getItems() const
{
    return items;
}

int Highlight::getItemCount() const
{
    return static_cast<int>(items.size());
}

bool Highlight::containsStory(int storyId) const
{
    for (std::size_t i = 0; i < items.size(); i++)
    {
        if (items[i].getStoryId() == storyId)
        {
            return true;
        }
    }
    return false;
}

bool Highlight::usesImage(const std::string& imageName) const
{
    if (coverImageName == imageName)
    {
        return true;
    }
    for (std::size_t i = 0; i < items.size(); i++)
    {
        if (items[i].usesFile(imageName))   // its picture or (B1) its video
        {
            return true;
        }
    }
    return false;
}

void Highlight::rename(const std::string& newTitle)
{
    checkTitle(newTitle);
    if (ErrorState::hasError())
    {
        return;
    }
    title = newTitle;
}

void Highlight::setCover(const std::string& imageName)
{
    for (std::size_t i = 0; i < items.size(); i++)
    {
        if (items[i].getImageName() == imageName)
        {
            coverImageName = imageName;
            return;
        }
    }
    ErrorState::report(ErrorState::VALIDATION, "The cover must be one of the highlight's stories.");
}

void Highlight::addItem(const HighlightItem& item)
{
    if (containsStory(item.getStoryId()))
    {
        ErrorState::report(ErrorState::VALIDATION, "That story is already in this highlight.");
        return;
    }
    if (static_cast<int>(items.size()) >= MAX_ITEMS)
    {
        ErrorState::report(ErrorState::VALIDATION, "A highlight holds at most 100 stories.");
        return;
    }
    items.push_back(item);
}

bool Highlight::removeItem(int storyId)
{
    for (std::size_t i = 0; i < items.size(); i++)
    {
        if (items[i].getStoryId() == storyId)
        {
            std::string removedPicture = items[i].getImageName();
            items.erase(items.begin() + i);
            if (removedPicture == coverImageName)
            {
                coverImageName = items.empty() ? "" : items[0].getImageName();
            }
            return true;
        }
    }
    return false;
}

// Layout: Id, owner Id, title, cover name, item count, then each item.
void Highlight::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, ownerId);
    BinaryIO::writeString(out, title);
    BinaryIO::writeString(out, coverImageName);
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(items.size()));
    for (std::size_t i = 0; i < items.size(); i++)
    {
        items[i].writeTo(out);
    }
}

void Highlight::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    ownerId = BinaryIO::readInt32(in);
    title = BinaryIO::readString(in);
    coverImageName = BinaryIO::readString(in);
    std::int32_t count = BinaryIO::readInt32(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (id <= 0 || ownerId <= 0 || count < 1 || count > MAX_ITEMS)
    {
        ErrorState::report(ErrorState::FILE, "stories.dat: a highlight record is damaged.");
        return;
    }
    checkTitle(title);
    if (ErrorState::hasError())
    {
        ErrorState::clear();
        ErrorState::report(ErrorState::FILE, "stories.dat: a highlight has a damaged title.");
        return;
    }
    items.clear();
    for (std::int32_t i = 0; i < count; i++)
    {
        HighlightItem item;
        item.readFrom(in);
        if (ErrorState::hasError())
        {
            return;
        }
        if (containsStory(item.getStoryId()))
        {
            ErrorState::report(ErrorState::FILE, "stories.dat: a highlight holds a story twice.");
            return;
        }
        items.push_back(item);
    }
    // The cover must be one of the items (re-establish the invariant).
    bool coverFound = false;
    for (std::size_t i = 0; i < items.size(); i++)
    {
        if (items[i].getImageName() == coverImageName)
        {
            coverFound = true;
        }
    }
    if (!coverFound)
    {
        coverImageName = items[0].getImageName();
    }
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int Highlight::getNextId()
{
    return nextId;
}

void Highlight::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
