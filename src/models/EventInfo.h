#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/Serializable.h"
#include "core/Time.h"

// EventInfo: the extra facts of a campus event that the event POST (X3,
// EventPost) does not hold - its category, when it ends, how many people
// may come, whether it was cancelled, and who checked in at the door.
//
// WHY A SEPARATE RECORD: posts.dat keeps its existing layout (handbook: do
// not break the files). The EventManager stores one EventInfo per event
// post in events.dat, linked BY THE POST'S ID. An event made before this
// existed simply has no EventInfo; the manager then uses the defaults.
//
// The answers (Going / Maybe / Can't go) stay on the EventPost - there is
// only one list of who is coming.
class EventInfo : public Serializable
{
public:
    static const std::uint8_t TAG_EVENT_INFO = 1;   // record tag in events.dat

    enum Category { ACADEMIC = 0, SOCIAL = 1, SPORTS = 2, CAREER = 3, CULTURAL = 4, WORKSHOP = 5, OTHER = 6 };
    static const int CATEGORY_COUNT = 7;
    static const int MAX_CAPACITY = 5000;

    EventInfo(int postId, Category category, const Time& endsAt, int capacity);
    EventInfo();   // for loading (and the defaults of an older event)

    int getPostId() const;
    Category getCategory() const;
    Time getEndsAt() const;          // Time(0) = no end time given
    bool hasEndTime() const;
    int getCapacity() const;         // 0 = no limit
    bool isCancelled() const;
    const DynamicArray<int>& getCheckedIn() const;
    bool isCheckedIn(int accountId) const;

    void setCategory(Category newCategory);
    void setEndsAt(const Time& newEndsAt);
    void setCapacity(int newCapacity);     // the manager checks the rules first
    void cancel();
    void checkIn(int accountId);           // nothing happens if already checked in
    void removeAccount(int accountId);     // an account was deleted

    static std::string getCategoryName(int category);   // "Academic", ...

    // Layout: post Id, category, end time, capacity, cancelled flag,
    // check-in count, each Id.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    int postId;
    Category category;
    Time endsAt;
    int capacity;
    bool cancelled;
    DynamicArray<int> checkedIn;
};
