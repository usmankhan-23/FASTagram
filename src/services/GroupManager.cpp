#include "services/GroupManager.h"

#include <fstream>

#include "core/ErrorState.h"

GroupManager::GroupManager(EventHub& eventHub)
    : events(eventHub),
      groupsChanged(false)
{
}

GroupManager::~GroupManager()
{
    for (std::size_t i = 0; i < groups.size(); i++)
    {
        delete groups[i];
    }
}

bool GroupManager::loadGroups(const FileManager& files)
{
    bool fileFound = files.fileExists("groups.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("groups.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open groups.dat.");
        return false;
    }
    int count = files.readHeader(in);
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
        if (tag != Group::TAG_SOCIETY_GROUP && tag != Group::TAG_STUDY_GROUP)
        {
            ErrorState::report(ErrorState::FILE, "groups.dat: unknown record tag.");
            return false;
        }
        Group* group = new Group();
        files.readRecordInto(bytes, *group, "groups.dat");
        if (!ErrorState::hasError() && group->getTypeTag() != tag)
        {
            ErrorState::report(ErrorState::FILE, "groups.dat: a record's tag does not match its kind.");
        }
        if (ErrorState::hasError())
        {
            delete group;   // do not leak the half-read object
            return false;
        }
        groups.push_back(group);
    }
    return true;
}

void GroupManager::saveGroups(const FileManager& files)
{
    std::ofstream out(files.getTempFilePath("groups.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(groups.size()));
    for (std::size_t i = 0; i < groups.size(); i++)
    {
        files.writeRecord(out, groups[i]->getTypeTag(), *groups[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write groups.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a record could not be written: keep the old file
    }
    files.replaceWithTempFile("groups.dat");
    if (ErrorState::hasError())
    {
        return;
    }
    groupsChanged = false;
}

bool GroupManager::haveGroupsChanged() const
{
    return groupsChanged;
}

Group* GroupManager::findGroup(int groupId) const
{
    for (std::size_t i = 0; i < groups.size(); i++)
    {
        if (groups[i]->getId() == groupId)
        {
            return groups[i];
        }
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Societies
// ---------------------------------------------------------------------------

Group* GroupManager::getSocietyGroup(int societyAccountId)
{
    for (std::size_t i = 0; i < groups.size(); i++)
    {
        if (groups[i]->getKind() == Group::SOCIETY && groups[i]->getOwnerId() == societyAccountId)
        {
            return groups[i];
        }
    }
    Group* group = new Group(Group::SOCIETY, "Members", "", societyAccountId);
    groups.push_back(group);
    groupsChanged = true;
    return group;
}

bool GroupManager::isSocietyMember(int societyAccountId, int accountId) const
{
    for (std::size_t i = 0; i < groups.size(); i++)
    {
        if (groups[i]->getKind() == Group::SOCIETY && groups[i]->getOwnerId() == societyAccountId)
        {
            return groups[i]->isMember(accountId);
        }
    }
    return false;
}

void GroupManager::joinSociety(int societyAccountId, int accountId)
{
    Group* group = getSocietyGroup(societyAccountId);
    if (!group->isMember(accountId))
    {
        group->addMember(accountId, GroupRole(GroupRole::MEMBER));
        groupsChanged = true;
        events.publish(InteractionEvent(InteractionEvent::GROUP_JOINED, accountId, societyAccountId, -1, "society"));
    }
}

void GroupManager::leaveSociety(int societyAccountId, int accountId)
{
    Group* group = getSocietyGroup(societyAccountId);
    if (group->isMember(accountId))
    {
        group->removeMember(accountId);
        groupsChanged = true;
        events.publish(InteractionEvent(InteractionEvent::GROUP_LEFT, accountId, societyAccountId, -1, "society"));
    }
}

// ---------------------------------------------------------------------------
// Study groups
// ---------------------------------------------------------------------------

DynamicArray<Group*> GroupManager::getStudyGroupsOf(int accountId) const
{
    DynamicArray<Group*> result;
    for (std::size_t i = 0; i < groups.size(); i++)
    {
        if (groups[i]->getKind() == Group::STUDY && groups[i]->isMember(accountId))
        {
            result.push_back(groups[i]);
        }
    }
    return result;
}

Group* GroupManager::createStudyGroup(const std::string& name, const std::string& description,
                                      int ownerId)
{
    Group* group = new Group(Group::STUDY, name, description, ownerId);   // may report a broken rule
    if (ErrorState::hasError())
    {
        delete group;   // the group broke a rule: it is not kept
        return nullptr;
    }
    groups.push_back(group);
    groupsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::GROUP_JOINED, ownerId, -1, -1, "created study group " + name));
    return group;
}

bool GroupManager::addStudyMember(int groupId, int byAccountId, int newMemberId)
{
    Group* group = findGroup(groupId);
    if (group == nullptr || !group->getRoleOf(byAccountId).canRemoveMembers() || group->isMember(newMemberId))
    {
        return false;
    }
    group->addMember(newMemberId, GroupRole(GroupRole::MEMBER));
    groupsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::GROUP_JOINED, newMemberId, byAccountId, -1, group->getName()));
    return true;
}

bool GroupManager::joinOpenStudyGroup(int groupId, int accountId)
{
    Group* group = findGroup(groupId);
    if (group == nullptr || group->getKind() != Group::STUDY || group->isMember(accountId))
    {
        return false;
    }
    group->addMember(accountId, GroupRole(GroupRole::MEMBER));
    groupsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::GROUP_JOINED, accountId, group->getOwnerId(), -1, group->getName()));
    return true;
}

bool GroupManager::removeStudyMember(int groupId, int byAccountId, int memberId)
{
    Group* group = findGroup(groupId);
    if (group == nullptr || !group->isMember(memberId))
    {
        return false;
    }
    bool leavingThemselves = byAccountId == memberId;
    if (!leavingThemselves && !group->getRoleOf(byAccountId).canRemoveMembers())
    {
        return false;
    }
    if (!leavingThemselves && memberId == group->getOwnerId())
    {
        return false;   // nobody can remove the owner
    }

    group->removeMember(memberId);
    if (memberId == group->getOwnerId())
    {
        group->handOverOwnership();
    }
    groupsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::GROUP_LEFT, memberId, byAccountId, -1, group->getName()));
    return true;
}

bool GroupManager::changeStudyRole(int groupId, int byAccountId, int memberId, GroupRole newRole)
{
    Group* group = findGroup(groupId);
    if (group == nullptr || !group->changeRole(byAccountId, memberId, newRole))
    {
        return false;
    }
    groupsChanged = true;
    return true;
}

// ---------------------------------------------------------------------------
// Listener
// ---------------------------------------------------------------------------

void GroupManager::onEvent(const InteractionEvent& event)
{
    if (event.getKind() == InteractionEvent::ACCOUNT_DELETED)
    {
        removeFromAllGroups(event.getActorId());
    }
}

void GroupManager::removeFromAllGroups(int accountId)
{
    for (std::size_t i = 0; i < groups.size();)
    {
        Group* group = groups[i];

        // A deleted society takes its member list with it.
        if (group->getKind() == Group::SOCIETY && group->getOwnerId() == accountId)
        {
            delete group;
            groups.erase(groups.begin() + i);
            groupsChanged = true;
            continue;
        }

        if (group->isMember(accountId))
        {
            group->removeMember(accountId);
            groupsChanged = true;
            // A study group whose owner left gets a new owner, or goes away
            // if nobody is left.
            if (group->getKind() == Group::STUDY && group->getOwnerId() == accountId)
            {
                if (!group->handOverOwnership())
                {
                    delete group;
                    groups.erase(groups.begin() + i);
                    continue;
                }
            }
        }
        i++;
    }
}
