#pragma once

#include <cstdint>
#include <string>
#include "core/DynamicArray.h"

#include "core/Serializable.h"
#include "models/GroupRole.h"

// Group is a list of member Ids with roles. It is used for two things:
//   SOCIETY : the members of a society account (X5). ownerId = the society's
//             account Id. Anyone may join or leave.
//   STUDY   : a private study group (X6) with its own feed and owner,
//             moderator and member roles.
//
// AGGREGATION: the group holds member IDS, not copies of the members (and
// not pointers). The accounts belong to the UserManager; the group only
// refers to them. Stored in groups.dat.
class Group : public Serializable
{
public:
    enum Kind { SOCIETY = 1, STUDY = 2 };

    static const std::uint8_t TAG_SOCIETY_GROUP = 1;
    static const std::uint8_t TAG_STUDY_GROUP = 2;
    static const int MAX_NAME_LENGTH = 40;

    // A new group (takes the next free Id). Reports a validation error (ErrorState)
    // for an empty or too long name.
    Group(Kind kind, const std::string& name, const std::string& description, int ownerId);
    Group();   // for loading

    int getId() const;
    Kind getKind() const;
    std::uint8_t getTypeTag() const;
    std::string getName() const;
    std::string getDescription() const;
    int getOwnerId() const;

    // --- Members ---
    const DynamicArray<int>& getMemberIds() const;
    int countMembers() const;
    bool isMember(int accountId) const;
    GroupRole getRoleOf(int accountId) const;   // NONE if not a member

    void addMember(int accountId, GroupRole role);   // does nothing if already a member
    void removeMember(int accountId);

    // Changes a member's role, if "byAccountId"'s role allows it (owner
    // only, and the owner's own role cannot change). Returns false otherwise.
    bool changeRole(int byAccountId, int memberId, GroupRole newRole);

    // When the owner leaves or is deleted, the longest-standing member
    // becomes the new owner (returns false if nobody is left).
    bool handOverOwnership();

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

private:
    static int nextId;

    int id;
    Kind kind;
    std::string name;
    std::string description;
    int ownerId;
    DynamicArray<int> memberIds;       // entry i: the member ...
    DynamicArray<GroupRole> roles;     // ... and their role
};
