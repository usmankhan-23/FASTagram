#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/Serializable.h"

// StudyRoomInfo - what turns a study group (X6, a Group) into a Study Room:
// its SUBJECT and course code, whether anyone may join (OPEN) or only by
// invitation, how many members it may have, and the minutes each member
// has studied with the room's focus timer.
//
// Like EventInfo, it is a separate record (rooms.dat) linked to the Group
// BY ID, so groups.dat keeps its layout. Members, roles and the room's
// posts are still the Group's - there is one member list.
class StudyRoomInfo : public Serializable
{
public:
    static const std::uint8_t TAG_ROOM = 1;   // record tag in rooms.dat
    static const int MAX_SUBJECT_LENGTH = 40;
    static const int MAX_COURSE_LENGTH = 12;
    static const int MAX_MEMBERS_LIMIT = 200;

    // New room info. Reports a validation error (ErrorState) if a rule is broken.
    StudyRoomInfo(int groupId, const std::string& subject, const std::string& courseCode, bool open,
                  int maxMembers);
    StudyRoomInfo();   // for loading

    int getGroupId() const;
    std::string getSubject() const;
    std::string getCourseCode() const;   // e.g. "CS1004" ("" = none)
    bool isOpen() const;
    int getMaxMembers() const;

    // Checks the same rules as the constructor; changes nothing if one is broken.
    void edit(const std::string& newSubject, const std::string& newCourseCode, bool open, int newMaxMembers);

    // Focus timer: minutes are added per member (a whole session at a time).
    void addStudyMinutes(int accountId, int minutes);
    int getStudyMinutes(int accountId) const;
    int getTotalStudyMinutes() const;
    const DynamicArray<int>& getStudyAccountIds() const;   // entry i ...
    const DynamicArray<int>& getStudyMinuteValues() const; // ... and its minutes
    void removeAccount(int accountId);

    // Layout: group Id, open flag, max members, subject, course code,
    // pair count, then each (account Id, minutes).
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    static void checkFields(const std::string& subject, const std::string& courseCode, int maxMembers);

    int groupId;
    std::string subject;
    std::string courseCode;
    bool open;
    int maxMembers;
    DynamicArray<int> studyAccountIds;
    DynamicArray<int> studyMinutes;
};
