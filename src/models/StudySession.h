#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/Serializable.h"
#include "core/Time.h"

// StudySession - one planned meeting of a Study Room: a topic, a start
// time, a length in minutes, where it happens (a room on campus or
// "Online"), and who is coming. Linked to its room by the Group's Id.
class StudySession : public Serializable
{
public:
    static const std::uint8_t TAG_SESSION = 2;   // record tag in rooms.dat
    static const int MAX_TOPIC_LENGTH = 60;
    static const int MAX_PLACE_LENGTH = 40;
    static const int MIN_MINUTES = 15;
    static const int MAX_MINUTES = 8 * 60;

    // New session. Reports a validation error (ErrorState) if a rule is
    // broken (then no Id is used up). "now" is the clock to compare with.
    StudySession(int groupId, int organiserId, const std::string& topic, const Time& startsAt, int minutes,
                 const std::string& place, const Time& now);
    StudySession();   // for loading

    int getId() const;
    int getGroupId() const;
    int getOrganiserId() const;
    std::string getTopic() const;
    Time getStartsAt() const;
    int getMinutes() const;
    Time getEndsAt() const;
    std::string getPlace() const;
    bool hasEnded(const Time& now) const;

    const DynamicArray<int>& getAttendeeIds() const;
    bool isAttending(int accountId) const;
    bool toggleAttending(int accountId);   // true = attending now
    void removeAccount(int accountId);

    bool isValid() const;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

private:
    static int nextId;
    int id;
    int groupId;
    int organiserId;
    std::string topic;
    Time startsAt;
    int minutes;
    std::string place;
    DynamicArray<int> attendeeIds;
};
