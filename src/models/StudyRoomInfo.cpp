#include "models/StudyRoomInfo.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

StudyRoomInfo::StudyRoomInfo(int roomGroupId, const std::string& roomSubject, const std::string& roomCourse,
                             bool roomOpen, int roomMaxMembers)
    : groupId(roomGroupId),
      subject(roomSubject),
      courseCode(roomCourse),
      open(roomOpen),
      maxMembers(roomMaxMembers)
{
    checkFields(roomSubject, roomCourse, roomMaxMembers);
}

StudyRoomInfo::StudyRoomInfo()
    : groupId(0), subject(""), courseCode(""), open(true), maxMembers(0)
{
}

void StudyRoomInfo::checkFields(const std::string& roomSubject, const std::string& roomCourse, int roomMaxMembers)
{
    if (roomSubject.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Say which subject the room is for.");
        return;
    }
    if (static_cast<int>(roomSubject.size()) > MAX_SUBJECT_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "The subject can have at most " +
                                                       std::to_string(MAX_SUBJECT_LENGTH) + " characters.");
        return;
    }
    if (static_cast<int>(roomCourse.size()) > MAX_COURSE_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "The course code can have at most " +
                                                       std::to_string(MAX_COURSE_LENGTH) + " characters.");
        return;
    }
    if (roomMaxMembers < 2 || roomMaxMembers > MAX_MEMBERS_LIMIT)
    {
        ErrorState::report(ErrorState::VALIDATION, "A room can have between 2 and " +
                                                       std::to_string(MAX_MEMBERS_LIMIT) + " members.");
    }
}

int StudyRoomInfo::getGroupId() const { return groupId; }
std::string StudyRoomInfo::getSubject() const { return subject; }
std::string StudyRoomInfo::getCourseCode() const { return courseCode; }
bool StudyRoomInfo::isOpen() const { return open; }
int StudyRoomInfo::getMaxMembers() const { return maxMembers; }
const DynamicArray<int>& StudyRoomInfo::getStudyAccountIds() const { return studyAccountIds; }
const DynamicArray<int>& StudyRoomInfo::getStudyMinuteValues() const { return studyMinutes; }

void StudyRoomInfo::edit(const std::string& newSubject, const std::string& newCourseCode, bool newOpen,
                         int newMaxMembers)
{
    checkFields(newSubject, newCourseCode, newMaxMembers);
    if (ErrorState::hasError())
    {
        return;
    }
    subject = newSubject;
    courseCode = newCourseCode;
    open = newOpen;
    maxMembers = newMaxMembers;
}

void StudyRoomInfo::addStudyMinutes(int accountId, int minutes)
{
    for (std::size_t i = 0; i < studyAccountIds.size(); i++)
    {
        if (studyAccountIds[i] == accountId)
        {
            studyMinutes[i] += minutes;
            return;
        }
    }
    studyAccountIds.push_back(accountId);
    studyMinutes.push_back(minutes);
}

int StudyRoomInfo::getStudyMinutes(int accountId) const
{
    for (std::size_t i = 0; i < studyAccountIds.size(); i++)
    {
        if (studyAccountIds[i] == accountId)
        {
            return studyMinutes[i];
        }
    }
    return 0;
}

int StudyRoomInfo::getTotalStudyMinutes() const
{
    int total = 0;
    for (std::size_t i = 0; i < studyMinutes.size(); i++)
    {
        total += studyMinutes[i];
    }
    return total;
}

void StudyRoomInfo::removeAccount(int accountId)
{
    for (std::size_t i = 0; i < studyAccountIds.size(); i++)
    {
        if (studyAccountIds[i] == accountId)
        {
            studyAccountIds.erase(studyAccountIds.begin() + i);
            studyMinutes.erase(studyMinutes.begin() + i);
            return;
        }
    }
}

void StudyRoomInfo::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, groupId);
    BinaryIO::writeBool(out, open);
    BinaryIO::writeInt32(out, maxMembers);
    BinaryIO::writeString(out, subject);
    BinaryIO::writeString(out, courseCode);
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(studyAccountIds.size()));
    for (std::size_t i = 0; i < studyAccountIds.size(); i++)
    {
        BinaryIO::writeInt32(out, studyAccountIds[i]);
        BinaryIO::writeInt32(out, studyMinutes[i]);
    }
}

void StudyRoomInfo::read(std::istream& in)
{
    groupId = BinaryIO::readInt32(in);
    open = BinaryIO::readBool(in);
    maxMembers = BinaryIO::readInt32(in);
    subject = BinaryIO::readString(in);
    courseCode = BinaryIO::readString(in);
    std::int32_t count = BinaryIO::readInt32(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (groupId <= 0 || subject.empty() || maxMembers < 2 || maxMembers > MAX_MEMBERS_LIMIT || count < 0 ||
        count > 100000)
    {
        ErrorState::report(ErrorState::FILE, "rooms.dat: a study room record is damaged.");
        return;
    }
    studyAccountIds.clear();
    studyMinutes.clear();
    for (std::int32_t i = 0; i < count; i++)
    {
        int accountId = BinaryIO::readInt32(in);
        int minutes = BinaryIO::readInt32(in);
        if (ErrorState::hasError())
        {
            return;
        }
        if (minutes < 0)
        {
            ErrorState::report(ErrorState::FILE, "rooms.dat: study minutes are damaged.");
            return;
        }
        studyAccountIds.push_back(accountId);
        studyMinutes.push_back(minutes);
    }
}
