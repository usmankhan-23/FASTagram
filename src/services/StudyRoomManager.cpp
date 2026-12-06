#include "services/StudyRoomManager.h"

#include <fstream>

#include "core/ErrorState.h"
#include "core/TextParser.h"

StudyRoomManager::StudyRoomManager(EventHub& eventHub, GroupManager& groupManager, const UserManager& userManager)
    : events(eventHub),
      groups(groupManager),
      users(userManager),
      roomsChanged(false)
{
}

StudyRoomManager::~StudyRoomManager()
{
    for (std::size_t i = 0; i < rooms.size(); i++)
    {
        delete rooms[i];
    }
    for (std::size_t i = 0; i < sessions.size(); i++)
    {
        delete sessions[i];
    }
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool StudyRoomManager::loadRooms(const FileManager& files)
{
    bool fileFound = files.fileExists("rooms.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("rooms.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open rooms.dat.");
        return false;
    }
    std::int32_t version = 0;
    int count = files.readHeader(in, ROOMS_FILE_VERSION, version);
    if (ErrorState::hasError())
    {
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (ErrorState::hasError())
        {
            return false;
        }
        // The tag decides which class reads the record (a small factory).
        if (tag == StudyRoomInfo::TAG_ROOM)
        {
            StudyRoomInfo* room = new StudyRoomInfo();
            files.readRecordInto(bytes, *room, "rooms.dat");
            if (ErrorState::hasError())
            {
                delete room;
                return false;
            }
            if (findStudyGroup(room->getGroupId()) == nullptr)
            {
                delete room;   // its study group is gone
                roomsChanged = true;
                continue;
            }
            rooms.push_back(room);
        }
        else if (tag == StudySession::TAG_SESSION)
        {
            StudySession* session = new StudySession();
            files.readRecordInto(bytes, *session, "rooms.dat");
            if (ErrorState::hasError())
            {
                delete session;
                return false;
            }
            if (findStudyGroup(session->getGroupId()) == nullptr)
            {
                delete session;
                roomsChanged = true;
                continue;
            }
            sessions.push_back(session);
        }
        else
        {
            ErrorState::report(ErrorState::FILE, "rooms.dat: unknown record tag " + std::to_string(tag) + ".");
            return false;
        }
    }
    return true;
}

void StudyRoomManager::saveRooms(const FileManager& files)
{
    std::ofstream out(files.getTempFilePath("rooms.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(rooms.size() + sessions.size()), ROOMS_FILE_VERSION);
    for (std::size_t i = 0; i < rooms.size(); i++)
    {
        files.writeRecord(out, StudyRoomInfo::TAG_ROOM, *rooms[i]);
    }
    for (std::size_t i = 0; i < sessions.size(); i++)
    {
        files.writeRecord(out, StudySession::TAG_SESSION, *sessions[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write rooms.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;
    }
    files.replaceWithTempFile("rooms.dat");
    if (!ErrorState::hasError())
    {
        roomsChanged = false;
    }
}

bool StudyRoomManager::haveRoomsChanged() const
{
    return roomsChanged;
}

// ---------------------------------------------------------------------------
// Rooms
// ---------------------------------------------------------------------------

Group* StudyRoomManager::findStudyGroup(int groupId) const
{
    Group* group = groups.findGroup(groupId);
    if (group == nullptr || group->getKind() != Group::STUDY)
    {
        return nullptr;
    }
    return group;
}

StudyRoomInfo* StudyRoomManager::findRoomInfo(int groupId) const
{
    for (std::size_t i = 0; i < rooms.size(); i++)
    {
        if (rooms[i]->getGroupId() == groupId)
        {
            return rooms[i];
        }
    }
    return nullptr;
}

bool StudyRoomManager::isRoom(int groupId) const
{
    return findRoomInfo(groupId) != nullptr && findStudyGroup(groupId) != nullptr;
}

Group* StudyRoomManager::createRoom(int ownerId, const std::string& name, const std::string& description,
                                    const std::string& subject, const std::string& courseCode, bool open,
                                    int maxMembers)
{
    if (users.findAccount(ownerId) == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "Please sign in first.");
        return nullptr;
    }
    // Check the room facts first, so a wrong subject leaves no empty group.
    StudyRoomInfo* info = new StudyRoomInfo(0, subject, courseCode, open, maxMembers);
    if (ErrorState::hasError())
    {
        delete info;
        return nullptr;
    }
    delete info;
    Group* group = groups.createStudyGroup(name, description, ownerId);   // the Group checks the name
    if (group == nullptr)
    {
        return nullptr;
    }
    rooms.push_back(new StudyRoomInfo(group->getId(), subject, courseCode, open, maxMembers));
    roomsChanged = true;
    return group;
}

void StudyRoomManager::editRoom(int groupId, int byAccountId, const std::string& subject,
                                const std::string& courseCode, bool open, int maxMembers)
{
    Group* group = findStudyGroup(groupId);
    StudyRoomInfo* info = findRoomInfo(groupId);
    if (group == nullptr || info == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This study room no longer exists.");
        return;
    }
    if (!group->getRoleOf(byAccountId).canRemoveMembers())
    {
        ErrorState::report(ErrorState::VALIDATION, "Only the room's owner or admins can change it.");
        return;
    }
    if (maxMembers < group->countMembers())
    {
        ErrorState::report(ErrorState::VALIDATION, "The room already has " + std::to_string(group->countMembers()) +
                                                       " members: the limit cannot be lower.");
        return;
    }
    info->edit(subject, courseCode, open, maxMembers);
    if (!ErrorState::hasError())
    {
        roomsChanged = true;
    }
}

void StudyRoomManager::joinRoom(int groupId, int accountId)
{
    Group* group = findStudyGroup(groupId);
    StudyRoomInfo* info = findRoomInfo(groupId);
    if (group == nullptr || info == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This study room no longer exists.");
        return;
    }
    if (group->isMember(accountId))
    {
        ErrorState::report(ErrorState::VALIDATION, "You are already in this room.");
        return;
    }
    if (!info->isOpen())
    {
        ErrorState::report(ErrorState::VALIDATION, "This room is invite-only. Ask its owner to add you.");
        return;
    }
    if (users.isBlockedEitherWay(accountId, group->getOwnerId()))
    {
        ErrorState::report(ErrorState::VALIDATION, "You cannot join this room.");
        return;
    }
    if (group->countMembers() >= info->getMaxMembers())
    {
        ErrorState::report(ErrorState::VALIDATION, "This room is full.");
        return;
    }
    if (groups.joinOpenStudyGroup(groupId, accountId))
    {
        events.publish(InteractionEvent(InteractionEvent::ROOM_JOINED, accountId, group->getOwnerId(), -1,
                                        info->getSubject()));
    }
}

void StudyRoomManager::leaveRoom(int groupId, int accountId)
{
    Group* group = findStudyGroup(groupId);
    if (group == nullptr || !group->isMember(accountId))
    {
        ErrorState::report(ErrorState::VALIDATION, "You are not in this room.");
        return;
    }
    groups.removeStudyMember(groupId, accountId, accountId);   // GROUP_LEFT cleans up attendance
    events.publish(InteractionEvent(InteractionEvent::ROOM_LEFT, accountId, -1, -1, group->getName()));
}

DynamicArray<Group*> StudyRoomManager::getRoomsOf(int accountId) const
{
    DynamicArray<Group*> result;
    for (std::size_t i = rooms.size(); i > 0; i--)
    {
        Group* group = findStudyGroup(rooms[i - 1]->getGroupId());
        if (group != nullptr && group->isMember(accountId))
        {
            result.push_back(group);
        }
    }
    return result;
}

DynamicArray<Group*> StudyRoomManager::discoverRooms(int viewerId, const std::string& text) const
{
    DynamicArray<Group*> result;
    for (std::size_t i = 0; i < rooms.size(); i++)
    {
        StudyRoomInfo* info = rooms[i];
        Group* group = findStudyGroup(info->getGroupId());
        if (group == nullptr || !info->isOpen() || group->isMember(viewerId) ||
            users.isBlockedEitherWay(viewerId, group->getOwnerId()))
        {
            continue;
        }
        std::string searchText = group->getName() + " " + info->getSubject() + " " + info->getCourseCode() + " " +
                                 group->getDescription();
        if (!text.empty() && !TextParser::containsIgnoringCase(searchText, text))
        {
            continue;
        }
        result.push_back(group);
    }
    // The busiest rooms first (insertion sort by member count).
    for (std::size_t i = 1; i < result.size(); i++)
    {
        for (std::size_t j = i; j > 0 && result[j - 1]->countMembers() < result[j]->countMembers(); j--)
        {
            Group* swapGroup = result[j];
            result[j] = result[j - 1];
            result[j - 1] = swapGroup;
        }
    }
    return result;
}

// ---------------------------------------------------------------------------
// Sessions
// ---------------------------------------------------------------------------

StudySession* StudyRoomManager::findSession(int sessionId) const
{
    for (std::size_t i = 0; i < sessions.size(); i++)
    {
        if (sessions[i]->getId() == sessionId)
        {
            return sessions[i];
        }
    }
    return nullptr;
}

StudySession* StudyRoomManager::scheduleSession(int groupId, int byAccountId, const std::string& topic,
                                                const std::string& whenText, int minutes, const std::string& place,
                                                const Time& now)
{
    Group* group = findStudyGroup(groupId);
    if (group == nullptr || !isRoom(groupId))
    {
        ErrorState::report(ErrorState::VALIDATION, "This study room no longer exists.");
        return nullptr;
    }
    if (!group->isMember(byAccountId))
    {
        ErrorState::report(ErrorState::VALIDATION, "Only members can plan sessions.");
        return nullptr;
    }
    Time startsAt;
    if (!Time::parseDateTime(whenText, startsAt))
    {
        ErrorState::report(ErrorState::VALIDATION, "Write the date and time like 2026-12-01 15:00.");
        return nullptr;
    }
    StudySession* session = new StudySession(groupId, byAccountId, topic, startsAt, minutes, place, now);
    if (ErrorState::hasError())
    {
        delete session;
        return nullptr;
    }
    sessions.push_back(session);
    roomsChanged = true;
    // Every other member hears about it (one notification each).
    const DynamicArray<int>& members = group->getMemberIds();
    for (std::size_t i = 0; i < members.size(); i++)
    {
        if (members[i] != byAccountId)
        {
            events.publish(InteractionEvent(InteractionEvent::STUDY_SESSION_ADDED, byAccountId, members[i], -1,
                                            topic + " in " + group->getName()));
        }
    }
    return session;
}

bool StudyRoomManager::toggleAttending(int sessionId, int accountId)
{
    StudySession* session = findSession(sessionId);
    if (session == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This session no longer exists.");
        return false;
    }
    Group* group = findStudyGroup(session->getGroupId());
    if (group == nullptr || !group->isMember(accountId))
    {
        ErrorState::report(ErrorState::VALIDATION, "Only members can join sessions.");
        return false;
    }
    bool attending = session->toggleAttending(accountId);
    roomsChanged = true;
    return attending;
}

void StudyRoomManager::cancelSession(int sessionId, int byAccountId)
{
    for (std::size_t i = 0; i < sessions.size(); i++)
    {
        if (sessions[i]->getId() != sessionId)
        {
            continue;
        }
        Group* group = findStudyGroup(sessions[i]->getGroupId());
        bool allowed = sessions[i]->getOrganiserId() == byAccountId ||
                       (group != nullptr && group->getOwnerId() == byAccountId);
        if (!allowed)
        {
            ErrorState::report(ErrorState::VALIDATION, "Only the organiser or the room owner can cancel a session.");
            return;
        }
        delete sessions[i];
        sessions.erase(sessions.begin() + i);
        roomsChanged = true;
        return;
    }
    ErrorState::report(ErrorState::VALIDATION, "This session no longer exists.");
}

DynamicArray<StudySession*> StudyRoomManager::getSessions(int groupId, int viewerId, const Time& now,
                                                          bool includePast) const
{
    DynamicArray<StudySession*> result;
    Group* group = findStudyGroup(groupId);
    if (group == nullptr || !group->isMember(viewerId))
    {
        return result;   // sessions are for members only
    }
    for (std::size_t i = 0; i < sessions.size(); i++)
    {
        if (sessions[i]->getGroupId() == groupId && (includePast || !sessions[i]->hasEnded(now)))
        {
            result.push_back(sessions[i]);
        }
    }
    for (std::size_t i = 1; i < result.size(); i++)
    {
        for (std::size_t j = i; j > 0 && result[j]->getStartsAt() < result[j - 1]->getStartsAt(); j--)
        {
            StudySession* swapSession = result[j];
            result[j] = result[j - 1];
            result[j - 1] = swapSession;
        }
    }
    return result;
}

DynamicArray<StudySession*> StudyRoomManager::getUpcomingSessionsFor(int accountId, const Time& now) const
{
    DynamicArray<StudySession*> result;
    for (std::size_t i = 0; i < sessions.size(); i++)
    {
        Group* group = findStudyGroup(sessions[i]->getGroupId());
        if (group != nullptr && group->isMember(accountId) && !sessions[i]->hasEnded(now))
        {
            result.push_back(sessions[i]);
        }
    }
    for (std::size_t i = 1; i < result.size(); i++)
    {
        for (std::size_t j = i; j > 0 && result[j]->getStartsAt() < result[j - 1]->getStartsAt(); j--)
        {
            StudySession* swapSession = result[j];
            result[j] = result[j - 1];
            result[j - 1] = swapSession;
        }
    }
    return result;
}

// ---------------------------------------------------------------------------
// Focus timer
// ---------------------------------------------------------------------------

void StudyRoomManager::recordFocus(int groupId, int accountId, int minutes)
{
    Group* group = findStudyGroup(groupId);
    StudyRoomInfo* info = findRoomInfo(groupId);
    if (group == nullptr || info == nullptr || !group->isMember(accountId))
    {
        ErrorState::report(ErrorState::VALIDATION, "Only members can record study time here.");
        return;
    }
    if (minutes < 1 || minutes > MAX_FOCUS_MINUTES)
    {
        ErrorState::report(ErrorState::VALIDATION, "A focus session lasts between 1 and " +
                                                       std::to_string(MAX_FOCUS_MINUTES) + " minutes.");
        return;
    }
    info->addStudyMinutes(accountId, minutes);
    roomsChanged = true;
}

void StudyRoomManager::getLeaderboard(int groupId, DynamicArray<int>& accountIds, DynamicArray<int>& minutes) const
{
    accountIds.clear();
    minutes.clear();
    StudyRoomInfo* info = findRoomInfo(groupId);
    Group* group = findStudyGroup(groupId);
    if (info == nullptr || group == nullptr)
    {
        return;
    }
    const DynamicArray<int>& ids = info->getStudyAccountIds();
    const DynamicArray<int>& values = info->getStudyMinuteValues();
    for (std::size_t i = 0; i < ids.size(); i++)
    {
        if (!group->isMember(ids[i]))
        {
            continue;   // people who left are not on the board
        }
        // Insert in order: most minutes first.
        std::size_t place = 0;
        while (place < minutes.size() && minutes[place] >= values[i])
        {
            place++;
        }
        accountIds.insert(accountIds.begin() + place, ids[i]);
        minutes.insert(minutes.begin() + place, values[i]);
    }
}

// ---------------------------------------------------------------------------
// Listening
// ---------------------------------------------------------------------------

void StudyRoomManager::removeAccountEverywhere(int accountId)
{
    for (std::size_t i = 0; i < sessions.size(); i++)
    {
        sessions[i]->removeAccount(accountId);
    }
    for (std::size_t i = 0; i < rooms.size(); i++)
    {
        rooms[i]->removeAccount(accountId);
    }
    roomsChanged = true;
}

void StudyRoomManager::onEvent(const InteractionEvent& event)
{
    if (event.getKind() == InteractionEvent::ACCOUNT_DELETED)
    {
        removeAccountEverywhere(event.getActorId());
    }
    else if (event.getKind() == InteractionEvent::GROUP_LEFT)
    {
        // The member stops attending the room's sessions (their minutes stay
        // in the record, but the leaderboard only shows members).
        int memberId = event.getActorId();
        for (std::size_t i = 0; i < sessions.size(); i++)
        {
            Group* group = findStudyGroup(sessions[i]->getGroupId());
            if (group != nullptr && !group->isMember(memberId) && sessions[i]->isAttending(memberId))
            {
                sessions[i]->removeAccount(memberId);
                roomsChanged = true;
            }
        }
    }
}
