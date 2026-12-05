#pragma once

#include <cstdint>
#include <string>

// GroupRole is a small VALUE CLASS for a person's role in a study group (X6):
// owner, moderator, member - or "none" for someone outside the group.
//
// "Permissions travel with the role": a screen never asks "who is this
// user?"; it asks the role, e.g.  group.getRoleOf(me).canPost().
class GroupRole
{
public:
    enum Kind { NONE = 0, MEMBER = 1, MODERATOR = 2, OWNER = 3 };

    GroupRole();
    explicit GroupRole(Kind kind);

    Kind getKind() const;
    std::string getName() const;           // "Owner", "Moderator", "Member", ""

    bool isMember() const;                 // any role except NONE
    bool canPost() const;                  // every member
    bool canDeleteAnyPost() const;         // moderators and the owner
    bool canChangeRoles() const;           // the owner only
    bool canRemoveMembers() const;         // moderators and the owner

    std::uint8_t toNumber() const;
    static GroupRole fromNumber(std::uint8_t number);   // reports a file error (ErrorState) for a bad number

private:
    Kind kind;
};
