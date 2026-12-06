#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "models/Group.h"
#include "services/FileManager.h"

// GroupManager owns every Group: society member lists (X5) and study
// groups (X6). Stored in groups.dat.
//
// OWNERSHIP: every Group* in "groups" was created with "new" and belongs to
// this manager, which deletes it. Others only read through the pointers.
//
// It is also an InteractionListener: when an account is deleted, it removes
// that account from every group (and the society group of a deleted
// society), so memberships go with the account (handbook section 7).
class GroupManager : public InteractionListener
{
public:
    explicit GroupManager(EventHub& eventHub);
    ~GroupManager() override;

    GroupManager(const GroupManager&) = delete;
    GroupManager& operator=(const GroupManager&) = delete;

    bool loadGroups(const FileManager& files);
    void saveGroups(const FileManager& files);
    bool haveGroupsChanged() const;

    Group* findGroup(int groupId) const;

    // --- Societies (X5) ---
    // The member list of a society account; created the first time it is needed.
    Group* getSocietyGroup(int societyAccountId);
    bool isSocietyMember(int societyAccountId, int accountId) const;
    void joinSociety(int societyAccountId, int accountId);
    void leaveSociety(int societyAccountId, int accountId);

    // --- Study groups (X6) ---
    DynamicArray<Group*> getStudyGroupsOf(int accountId) const;
    // Creates a group with "ownerId" as its owner. Reports a validation error (ErrorState).
    Group* createStudyGroup(const std::string& name, const std::string& description, int ownerId);
    // Adds a member if "byAccountId" may (owner or moderator). Returns false otherwise.
    bool addStudyMember(int groupId, int byAccountId, int newMemberId);
    // Removes a member if allowed (a moderator/owner, or the member leaving).
    bool removeStudyMember(int groupId, int byAccountId, int memberId);
    // Study rooms: an OPEN room lets anyone join by themselves (the
    // StudyRoomManager checks that the room is open and not full first).
    bool joinOpenStudyGroup(int groupId, int accountId);
    bool changeStudyRole(int groupId, int byAccountId, int memberId, GroupRole newRole);

    void onEvent(const InteractionEvent& event) override;

private:
    void removeFromAllGroups(int accountId);

    EventHub& events;
    DynamicArray<Group*> groups;
    bool groupsChanged;
};
