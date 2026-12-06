#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "core/Time.h"
#include "models/Group.h"
#include "models/StudyRoomInfo.h"
#include "models/StudySession.h"
#include "services/FileManager.h"
#include "services/GroupManager.h"
#include "services/UserManager.h"

// StudyRoomManager - Study Rooms: create and join rooms for a subject, plan
// study SESSIONS (time, place, who is coming), and count focus-timer
// minutes per member (a small leaderboard).
//
// A study room IS a study group (X6): the Group keeps the members, roles
// and the room's posts, and the existing study-group screens still work.
// This manager adds the room facts (StudyRoomInfo) and the sessions, both
// stored in rooms.dat (optional: older data has none).
//
// OWNERSHIP: every StudyRoomInfo* and StudySession* is created with "new"
// and deleted by this manager. Copying is not allowed.
//
// RULES: anyone may join an OPEN room that is not full (and whose owner
// has not blocked them); an invite-only room is joined through the owner
// (the study group's own "add member"). Only members see sessions and plan
// them; only the session's organiser or the room owner cancels one.
// LISTENS for ACCOUNT_DELETED and GROUP_LEFT (attendance and minutes go).
class StudyRoomManager : public InteractionListener
{
public:
    static const std::int32_t ROOMS_FILE_VERSION = 1;
    static const int MAX_FOCUS_MINUTES = 180;   // one focus session at most

    StudyRoomManager(EventHub& eventHub, GroupManager& groupManager, const UserManager& userManager);
    ~StudyRoomManager() override;
    StudyRoomManager(const StudyRoomManager&) = delete;
    StudyRoomManager& operator=(const StudyRoomManager&) = delete;

    // --- Files ---
    bool loadRooms(const FileManager& files);   // false (no error) if there is no rooms.dat
    void saveRooms(const FileManager& files);
    bool haveRoomsChanged() const;

    // --- Rooms ---
    Group* createRoom(int ownerId, const std::string& name, const std::string& description,
                      const std::string& subject, const std::string& courseCode, bool open, int maxMembers);
    void editRoom(int groupId, int byAccountId, const std::string& subject, const std::string& courseCode,
                  bool open, int maxMembers);
    void joinRoom(int groupId, int accountId);
    void leaveRoom(int groupId, int accountId);

    bool isRoom(int groupId) const;
    StudyRoomInfo* findRoomInfo(int groupId) const;
    // Rooms the account is a member of (newest first).
    DynamicArray<Group*> getRoomsOf(int accountId) const;
    // Open rooms the account is NOT in yet, matching the text (name,
    // subject, course code); the busiest first.
    DynamicArray<Group*> discoverRooms(int viewerId, const std::string& text) const;

    // --- Sessions (members only) ---
    StudySession* scheduleSession(int groupId, int byAccountId, const std::string& topic, const std::string& whenText,
                                  int minutes, const std::string& place, const Time& now);
    bool toggleAttending(int sessionId, int accountId);   // true = attending now
    void cancelSession(int sessionId, int byAccountId);
    // A room's sessions, soonest first (past ones only if includePast).
    DynamicArray<StudySession*> getSessions(int groupId, int viewerId, const Time& now, bool includePast) const;
    // Every upcoming session in the account's rooms, soonest first.
    DynamicArray<StudySession*> getUpcomingSessionsFor(int accountId, const Time& now) const;
    StudySession* findSession(int sessionId) const;

    // --- Focus timer ---
    void recordFocus(int groupId, int accountId, int minutes);
    // Members by studied minutes, most first (Ids and minutes, same order).
    void getLeaderboard(int groupId, DynamicArray<int>& accountIds, DynamicArray<int>& minutes) const;

    void onEvent(const InteractionEvent& event) override;

private:
    Group* findStudyGroup(int groupId) const;
    void removeAccountEverywhere(int accountId);

    EventHub& events;
    GroupManager& groups;
    const UserManager& users;
    DynamicArray<StudyRoomInfo*> rooms;
    DynamicArray<StudySession*> sessions;
    bool roomsChanged;
};
