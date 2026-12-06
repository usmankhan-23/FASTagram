#include "models/EventInfo.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

EventInfo::EventInfo(int eventPostId, Category eventCategory, const Time& eventEndsAt, int eventCapacity)
    : postId(eventPostId),
      category(eventCategory),
      endsAt(eventEndsAt),
      capacity(eventCapacity),
      cancelled(false)
{
}

EventInfo::EventInfo()
    : postId(0),
      category(OTHER),
      endsAt(Time(0)),
      capacity(0),
      cancelled(false)
{
}

int EventInfo::getPostId() const { return postId; }
EventInfo::Category EventInfo::getCategory() const { return category; }
Time EventInfo::getEndsAt() const { return endsAt; }
bool EventInfo::hasEndTime() const { return endsAt.getSeconds() > 0; }
int EventInfo::getCapacity() const { return capacity; }
bool EventInfo::isCancelled() const { return cancelled; }
const DynamicArray<int>& EventInfo::getCheckedIn() const { return checkedIn; }

bool EventInfo::isCheckedIn(int accountId) const
{
    for (std::size_t i = 0; i < checkedIn.size(); i++)
    {
        if (checkedIn[i] == accountId)
        {
            return true;
        }
    }
    return false;
}

void EventInfo::setCategory(Category newCategory) { category = newCategory; }
void EventInfo::setEndsAt(const Time& newEndsAt) { endsAt = newEndsAt; }
void EventInfo::setCapacity(int newCapacity) { capacity = newCapacity; }
void EventInfo::cancel() { cancelled = true; }

void EventInfo::checkIn(int accountId)
{
    if (!isCheckedIn(accountId))
    {
        checkedIn.push_back(accountId);
    }
}

void EventInfo::removeAccount(int accountId)
{
    for (std::size_t i = 0; i < checkedIn.size(); i++)
    {
        if (checkedIn[i] == accountId)
        {
            checkedIn.erase(checkedIn.begin() + i);
            return;
        }
    }
}

std::string EventInfo::getCategoryName(int value)
{
    switch (value)
    {
    case ACADEMIC: return "Academic";
    case SOCIAL:   return "Social";
    case SPORTS:   return "Sports";
    case CAREER:   return "Career";
    case CULTURAL: return "Cultural";
    case WORKSHOP: return "Workshop";
    default:       return "Other";
    }
}

void EventInfo::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, postId);
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(category));
    BinaryIO::writeInt64(out, endsAt.getSeconds());
    BinaryIO::writeInt32(out, capacity);
    BinaryIO::writeBool(out, cancelled);
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(checkedIn.size()));
    for (std::size_t i = 0; i < checkedIn.size(); i++)
    {
        BinaryIO::writeInt32(out, checkedIn[i]);
    }
}

void EventInfo::read(std::istream& in)
{
    postId = BinaryIO::readInt32(in);
    std::uint8_t categoryNumber = BinaryIO::readUInt8(in);
    endsAt = Time(BinaryIO::readInt64(in));
    capacity = BinaryIO::readInt32(in);
    cancelled = BinaryIO::readBool(in);
    std::int32_t count = BinaryIO::readInt32(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (postId <= 0 || categoryNumber >= CATEGORY_COUNT || capacity < 0 || capacity > MAX_CAPACITY ||
        count < 0 || count > 100000)
    {
        ErrorState::report(ErrorState::FILE, "events.dat: an event record is damaged.");
        return;
    }
    category = static_cast<Category>(categoryNumber);
    checkedIn.clear();
    for (std::int32_t i = 0; i < count; i++)
    {
        int accountId = BinaryIO::readInt32(in);
        if (ErrorState::hasError())
        {
            return;
        }
        checkedIn.push_back(accountId);
    }
}
