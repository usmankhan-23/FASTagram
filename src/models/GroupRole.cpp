#include "models/GroupRole.h"

#include "core/ErrorState.h"

GroupRole::GroupRole()
    : kind(NONE)
{
}

GroupRole::GroupRole(Kind roleKind)
    : kind(roleKind)
{
}

GroupRole::Kind GroupRole::getKind() const
{
    return kind;
}

std::string GroupRole::getName() const
{
    switch (kind)
    {
    case OWNER:     return "Owner";
    case MODERATOR: return "Moderator";
    case MEMBER:    return "Member";
    case NONE:      return "";
    }
    return "";
}

bool GroupRole::isMember() const
{
    return kind != NONE;
}

bool GroupRole::canPost() const
{
    return kind != NONE;
}

bool GroupRole::canDeleteAnyPost() const
{
    return kind == MODERATOR || kind == OWNER;
}

bool GroupRole::canChangeRoles() const
{
    return kind == OWNER;
}

bool GroupRole::canRemoveMembers() const
{
    return kind == MODERATOR || kind == OWNER;
}

std::uint8_t GroupRole::toNumber() const
{
    return static_cast<std::uint8_t>(kind);
}

GroupRole GroupRole::fromNumber(std::uint8_t number)
{
    if (number > OWNER)
    {
        ErrorState::report(ErrorState::FILE, "groups.dat: a member has a damaged role.");
        return GroupRole(MEMBER);
    }
    return GroupRole(static_cast<Kind>(number));
}
