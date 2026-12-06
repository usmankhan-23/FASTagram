#include "models/StudySession.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int StudySession::nextId = 1;

StudySession::StudySession(int roomGroupId, int organiser, const std::string& sessionTopic, const Time& when,
                           int length, const std::string& where, const Time& now)
    : id(0),
      groupId(roomGroupId),
      organiserId(organiser),
      topic(sessionTopic),
      startsAt(when),
      minutes(length),
      place(where)
{
    if (sessionTopic.empty() || static_cast<int>(sessionTopic.size()) > MAX_TOPIC_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Give the session a topic (at most " +
                                                       std::to_string(MAX_TOPIC_LENGTH) + " characters).");
        return;
    }
    if (where.empty() || static_cast<int>(where.size()) > MAX_PLACE_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Say where you meet (a room, or \"Online\").");
        return;
    }
    if (length < MIN_MINUTES || length > MAX_MINUTES)
    {
        ErrorState::report(ErrorState::VALIDATION, "A session lasts between " + std::to_string(MIN_MINUTES) +
                                                       " minutes and " + std::to_string(MAX_MINUTES / 60) + " hours.");
        return;
    }
    if (!(now < when))
    {
        ErrorState::report(ErrorState::VALIDATION, "The session must be in the future.");
        return;
    }
    id = nextId;
    nextId++;
    attendeeIds.push_back(organiser);   // the organiser is coming
}

StudySession::StudySession()
    : id(0), groupId(0), organiserId(0), topic(""), startsAt(Time(0)), minutes(0), place("")
{
}

int StudySession::getId() const { return id; }
int StudySession::getGroupId() const { return groupId; }
int StudySession::getOrganiserId() const { return organiserId; }
std::string StudySession::getTopic() const { return topic; }
Time StudySession::getStartsAt() const { return startsAt; }
int StudySession::getMinutes() const { return minutes; }
Time StudySession::getEndsAt() const { return Time(startsAt.getSeconds() + static_cast<std::int64_t>(minutes) * 60); }
std::string StudySession::getPlace() const { return place; }
bool StudySession::hasEnded(const Time& now) const { return !(now < getEndsAt()); }
const DynamicArray<int>& StudySession::getAttendeeIds() const { return attendeeIds; }
bool StudySession::isValid() const { return id > 0; }

bool StudySession::isAttending(int accountId) const
{
    for (std::size_t i = 0; i < attendeeIds.size(); i++)
    {
        if (attendeeIds[i] == accountId)
        {
            return true;
        }
    }
    return false;
}

bool StudySession::toggleAttending(int accountId)
{
    for (std::size_t i = 0; i < attendeeIds.size(); i++)
    {
        if (attendeeIds[i] == accountId)
        {
            attendeeIds.erase(attendeeIds.begin() + i);
            return false;
        }
    }
    attendeeIds.push_back(accountId);
    return true;
}

void StudySession::removeAccount(int accountId)
{
    for (std::size_t i = 0; i < attendeeIds.size(); i++)
    {
        if (attendeeIds[i] == accountId)
        {
            attendeeIds.erase(attendeeIds.begin() + i);
            return;
        }
    }
}

void StudySession::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, groupId);
    BinaryIO::writeInt32(out, organiserId);
    BinaryIO::writeInt64(out, startsAt.getSeconds());
    BinaryIO::writeInt32(out, minutes);
    BinaryIO::writeString(out, topic);
    BinaryIO::writeString(out, place);
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(attendeeIds.size()));
    for (std::size_t i = 0; i < attendeeIds.size(); i++)
    {
        BinaryIO::writeInt32(out, attendeeIds[i]);
    }
}

void StudySession::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    groupId = BinaryIO::readInt32(in);
    organiserId = BinaryIO::readInt32(in);
    startsAt = Time(BinaryIO::readInt64(in));
    minutes = BinaryIO::readInt32(in);
    topic = BinaryIO::readString(in);
    place = BinaryIO::readString(in);
    std::int32_t count = BinaryIO::readInt32(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (id <= 0 || groupId <= 0 || minutes < MIN_MINUTES || minutes > MAX_MINUTES || topic.empty() || count < 0 ||
        count > 100000)
    {
        ErrorState::report(ErrorState::FILE, "rooms.dat: a study session record is damaged.");
        return;
    }
    attendeeIds.clear();
    for (std::int32_t i = 0; i < count; i++)
    {
        int accountId = BinaryIO::readInt32(in);
        if (ErrorState::hasError())
        {
            return;
        }
        attendeeIds.push_back(accountId);
    }
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int StudySession::getNextId() { return nextId; }

void StudySession::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
