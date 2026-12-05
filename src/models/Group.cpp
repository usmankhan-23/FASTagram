#include "models/Group.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Group::nextId = 1;

Group::Group(Kind groupKind, const std::string& groupName, const std::string& groupDescription,
             int owner)
    : id(0),
      kind(groupKind),
      name(groupName),
      description(groupDescription),
      ownerId(owner)
{
    if (groupName.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Give the group a name.");
        return;
    }
    if (static_cast<int>(groupName.size()) > MAX_NAME_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Group names are at most 40 characters.");
        return;
    }
    // In a study group, the creator is the first member and the owner.
    if (kind == STUDY)
    {
        addMember(owner, GroupRole(GroupRole::OWNER));
    }
    id = nextId;
    nextId++;
}

Group::Group()
    : id(0),
      kind(STUDY),
      ownerId(0)
{
}

int Group::getId() const
{
    return id;
}

Group::Kind Group::getKind() const
{
    return kind;
}

std::uint8_t Group::getTypeTag() const
{
    if (kind == SOCIETY)
    {
        return TAG_SOCIETY_GROUP;
    }
    return TAG_STUDY_GROUP;
}

std::string Group::getName() const
{
    return name;
}

std::string Group::getDescription() const
{
    return description;
}

int Group::getOwnerId() const
{
    return ownerId;
}

const DynamicArray<int>& Group::getMemberIds() const
{
    return memberIds;
}

int Group::countMembers() const
{
    return static_cast<int>(memberIds.size());
}

bool Group::isMember(int accountId) const
{
    return getRoleOf(accountId).isMember();
}

GroupRole Group::getRoleOf(int accountId) const
{
    for (std::size_t i = 0; i < memberIds.size(); i++)
    {
        if (memberIds[i] == accountId)
        {
            return roles[i];
        }
    }
    return GroupRole(GroupRole::NONE);
}

void Group::addMember(int accountId, GroupRole role)
{
    if (isMember(accountId))
    {
        return;
    }
    memberIds.push_back(accountId);
    roles.push_back(role);
}

void Group::removeMember(int accountId)
{
    for (std::size_t i = 0; i < memberIds.size(); i++)
    {
        if (memberIds[i] == accountId)
        {
            memberIds.erase(memberIds.begin() + i);
            roles.erase(roles.begin() + i);
            return;
        }
    }
}

bool Group::changeRole(int byAccountId, int memberId, GroupRole newRole)
{
    if (!getRoleOf(byAccountId).canChangeRoles() || memberId == ownerId)
    {
        return false;
    }
    if (newRole.getKind() == GroupRole::OWNER || newRole.getKind() == GroupRole::NONE)
    {
        return false;   // there is one owner; removing is removeMember()
    }
    for (std::size_t i = 0; i < memberIds.size(); i++)
    {
        if (memberIds[i] == memberId)
        {
            roles[i] = newRole;
            return true;
        }
    }
    return false;
}

bool Group::handOverOwnership()
{
    if (memberIds.empty())
    {
        return false;
    }
    ownerId = memberIds[0];
    roles[0] = GroupRole(GroupRole::OWNER);
    return true;
}

// Layout: Id, kind, owner Id, name, description, member count, then each member
// Id with its role number.
void Group::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(kind));
    BinaryIO::writeInt32(out, ownerId);
    BinaryIO::writeString(out, name);
    BinaryIO::writeString(out, description);
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(memberIds.size()));
    for (std::size_t i = 0; i < memberIds.size(); i++)
    {
        BinaryIO::writeInt32(out, memberIds[i]);
        BinaryIO::writeUInt8(out, roles[i].toNumber());
    }
}

void Group::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    std::uint8_t kindNumber = BinaryIO::readUInt8(in);
    ownerId = BinaryIO::readInt32(in);
    name = BinaryIO::readString(in);
    description = BinaryIO::readString(in);
    std::int32_t count = BinaryIO::readInt32(in);
    if (id <= 0 || name.empty() || count < 0 || count > 100000 ||
        (kindNumber != SOCIETY && kindNumber != STUDY))
    {
        ErrorState::report(ErrorState::FILE, "groups.dat: a group record is damaged.");
        return;
    }
    kind = static_cast<Kind>(kindNumber);
    memberIds.clear();
    roles.clear();
    for (std::int32_t i = 0; i < count; i++)
    {
        memberIds.push_back(BinaryIO::readInt32(in));
        roles.push_back(GroupRole::fromNumber(BinaryIO::readUInt8(in)));
    }
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int Group::getNextId()
{
    return nextId;
}

void Group::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
