#include "services/UserManager.h"

#include <fstream>
#include <iostream>
#include <sstream>

#include "core/ErrorState.h"
#include "core/RollNumber.h"
#include "core/TextParser.h"
#include "services/AccountFactory.h"

UserManager::UserManager(EventHub& eventHub)
    : events(eventHub),
      accountsChanged(false),
      relationsChanged(false)
{
}

UserManager::~UserManager()
{
    // This manager owns the objects, so it deletes them.
    for (std::size_t i = 0; i < accounts.size(); i++)
    {
        delete accounts[i];
    }
    for (std::size_t i = 0; i < relations.size(); i++)
    {
        delete relations[i];
    }
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool UserManager::loadAccounts(const FileManager& files)
{
    bool fileFound = files.fileExists("users.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("users.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open users.dat.");
        return false;
    }

    int count = files.readHeader(in);
    if (ErrorState::hasError())
    {
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        // Tag -> FACTORY makes the right class -> the object reads itself.
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (ErrorState::hasError())
        {
            return false;
        }
        Account* account = AccountFactory::createEmpty(tag);
        if (account == nullptr)
        {
            return false;   // unknown tag: the factory reported it
        }
        files.readRecordInto(bytes, *account, "users.dat");
        if (ErrorState::hasError())
        {
            delete account;   // do not leak the half-read object
            return false;
        }
        accounts.push_back(account);
    }
    return true;
}

bool UserManager::loadRelations(const FileManager& files)
{
    bool fileFound = files.fileExists("follows.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("follows.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open follows.dat.");
        return false;
    }

    // The header says which layout the records use (version 1 or 2).
    std::int32_t version = 0;
    int count = files.readHeader(in, RELATIONS_FILE_VERSION, version);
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
        if (tag != Relation::TAG_RELATION)
        {
            ErrorState::report(ErrorState::FILE, "follows.dat: unknown record tag.");
            return false;
        }
        Relation* relation = new Relation();
        if (version == RELATIONS_FILE_VERSION)
        {
            files.readRecordInto(bytes, *relation, "follows.dat");   // current layout
        }
        else
        {
            // Version 1: read the old layout; the relation gets a new Id.
            std::istringstream recordIn(bytes, std::ios::binary);
            relation->readVersion1(recordIn);
            if (!ErrorState::hasError() && recordIn.peek() != std::char_traits<char>::eof())
            {
                ErrorState::report(ErrorState::FILE, "follows.dat: a record is longer than its kind expects (damaged file).");
            }
        }
        if (ErrorState::hasError())
        {
            delete relation;   // do not leak the half-read object
            return false;
        }

        // Relations of accounts that no longer exist are dropped.
        if (findAccount(relation->getFromId()) == nullptr || findAccount(relation->getToId()) == nullptr)
        {
            delete relation;
            relationsChanged = true;
        }
        else
        {
            relations.push_back(relation);
        }
    }

    // An old file is saved again in the new layout (the next save writes version 2).
    if (version != RELATIONS_FILE_VERSION)
    {
        relationsChanged = true;
    }
    return true;
}

void UserManager::saveAccounts(const FileManager& files)
{
    std::ofstream out(files.getTempFilePath("users.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(accounts.size()));
    for (std::size_t i = 0; i < accounts.size(); i++)
    {
        // The MANAGER writes the type tag; the object writes the rest.
        files.writeRecord(out, accounts[i]->getTypeTag(), *accounts[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write users.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a record could not be written: keep the old file
    }
    files.replaceWithTempFile("users.dat");
    if (ErrorState::hasError())
    {
        return;
    }
    accountsChanged = false;
}

void UserManager::saveRelations(const FileManager& files)
{
    std::ofstream out(files.getTempFilePath("follows.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(relations.size()), RELATIONS_FILE_VERSION);
    for (std::size_t i = 0; i < relations.size(); i++)
    {
        files.writeRecord(out, Relation::TAG_RELATION, *relations[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write follows.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;
    }
    files.replaceWithTempFile("follows.dat");
    if (ErrorState::hasError())
    {
        return;
    }
    relationsChanged = false;
}

bool UserManager::haveAccountsChanged() const
{
    return accountsChanged;
}

bool UserManager::haveRelationsChanged() const
{
    return relationsChanged;
}

// ---------------------------------------------------------------------------
// Accounts
// ---------------------------------------------------------------------------

void UserManager::checkUnique(const std::string& username, const std::string& rollNumberText,
                              int ignoreAccountId) const
{
    std::string wanted = TextParser::toLowercase(username);
    std::string wantedRoll = TextParser::toLowercase(rollNumberText);
    for (std::size_t i = 0; i < accounts.size(); i++)
    {
        if (accounts[i]->getId() == ignoreAccountId)
        {
            continue;
        }
        if (accounts[i]->getUsername() == wanted)
        {
            ErrorState::report(ErrorState::VALIDATION, "That username is already taken.");
            return;
        }
        if (!wantedRoll.empty() && accounts[i]->getRollNumberText() == wantedRoll)
        {
            ErrorState::report(ErrorState::VALIDATION, "An account with this roll number already exists.");
            return;
        }
    }
}

Account* UserManager::signUp(std::uint8_t typeTag, const std::string& username,
                             const std::string& displayName, const std::string& password,
                             const std::string& rollNumberText)
{
    // Check that the name and roll number are free BEFORE creating anything.
    std::string roll = "";
    if (typeTag == Account::TAG_STUDENT)
    {
        roll = rollNumberText;
    }
    checkUnique(username, roll, -1);
    if (ErrorState::hasError())
    {
        return nullptr;
    }

    // The factory picks the class; the class checks its own rules.
    Account* account = AccountFactory::createNew(typeTag, username, displayName, password, roll);
    if (account == nullptr)
    {
        return nullptr;   // a rule was broken: the factory reported it
    }
    accounts.push_back(account);
    accountsChanged = true;

    events.publish(InteractionEvent(InteractionEvent::ACCOUNT_CREATED, account->getId(), -1, -1,
                                    "@" + account->getUsername() + " (" + account->getTypeName() + ")"));
    return account;
}

int UserManager::logIn(const std::string& username, const std::string& password)
{
    if (password.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Please enter your password.");
        return 0;
    }
    Account* account = findByUsername(username);
    // The same message for both mistakes, so nobody can find out which
    // usernames exist by trying.
    if (account == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "Wrong username or password.");
        return 0;
    }
    PasswordHasher::Result result = account->verifyPassword(password);
    if (result == PasswordHasher::DAMAGED)
    {
        // Never guess with a record that cannot be read: say so clearly
        // instead of pretending the password was wrong.
        std::cout << "[FASTagram] The password record of account " << account->getId()
                  << " is damaged or uses an unknown format." << std::endl;
        ErrorState::report(ErrorState::VALIDATION,
                           "This account's sign-in data is damaged. Restore a backup (Settings) to sign in.");
        return 0;
    }
    if (result != PasswordHasher::MATCH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Wrong username or password.");
        return 0;
    }

    // B6 migration: an old FNV-1a record is replaced by a PBKDF2 record now
    // that the password is known to be right. If that fails, the log-in still
    // works with the old record and the upgrade is tried again next time.
    if (account->needsPasswordUpgrade())
    {
        account->upgradePasswordRecord(password);
        if (ErrorState::hasError())
        {
            std::cout << "[FASTagram] Could not upgrade a password record: "
                      << ErrorState::getMessage() << std::endl;
            ErrorState::clear();
        }
        else
        {
            accountsChanged = true;   // saved at the end of this frame (D1)
            std::cout << "[FASTagram] Password storage of account " << account->getId()
                      << " upgraded to PBKDF2-HMAC-SHA256." << std::endl;
        }
    }
    events.publish(InteractionEvent(InteractionEvent::LOGGED_IN, account->getId(), -1, -1, ""));
    return account->getId();
}

Account* UserManager::findAccount(int accountId) const
{
    for (std::size_t i = 0; i < accounts.size(); i++)
    {
        if (accounts[i]->getId() == accountId)
        {
            return accounts[i];
        }
    }
    return nullptr;
}

Account* UserManager::findByUsername(const std::string& username) const
{
    std::string wanted = TextParser::toLowercase(username);
    if (!wanted.empty() && wanted[0] == '@')
    {
        wanted = wanted.substr(1);
    }
    for (std::size_t i = 0; i < accounts.size(); i++)
    {
        if (accounts[i]->getUsername() == wanted)
        {
            return accounts[i];
        }
    }
    return nullptr;
}

const DynamicArray<Account*>& UserManager::getAccounts() const
{
    return accounts;
}

std::string UserManager::getDisplayName(int accountId) const
{
    Account* account = findAccount(accountId);
    if (account == nullptr)
    {
        return "Deleted account";
    }
    return account->getDisplayName();
}

void UserManager::updateProfile(int accountId, const std::string& displayName,
                                const std::string& username, const std::string& bio)
{
    Account* account = findAccount(accountId);
    if (account == nullptr)
    {
        return;
    }

    // Check every value first, so a mistake changes NOTHING.
    std::string cleanName = Account::cleanUsername(username);
    if (ErrorState::hasError())
    {
        return;
    }
    Account::checkDisplayName(displayName);
    if (ErrorState::hasError())
    {
        return;
    }
    if (static_cast<int>(bio.size()) > Account::MAX_BIO_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "The bio is at most 150 characters.");
        return;
    }
    checkUnique(cleanName, "", accountId);
    if (ErrorState::hasError())
    {
        return;
    }

    account->setDisplayName(displayName);
    account->setUsername(cleanName);
    account->setBio(bio);
    accountsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::PROFILE_EDITED, accountId, -1, -1, ""));
}

void UserManager::changePassword(int accountId, const std::string& newPassword)
{
    Account* account = findAccount(accountId);
    if (account != nullptr)
    {
        account->setPassword(newPassword);
        if (ErrorState::hasError())
        {
            return;
        }
        accountsChanged = true;
    }
}

void UserManager::setAvatar(int accountId, const std::string& imageName)
{
    Account* account = findAccount(accountId);
    if (account != nullptr)
    {
        account->setAvatarName(imageName);
        if (ErrorState::hasError())
        {
            return;
        }
        accountsChanged = true;
        events.publish(InteractionEvent(InteractionEvent::PROFILE_EDITED, accountId, -1, -1, "avatar"));
    }
}

void UserManager::setPrivate(int accountId, bool makePrivate)
{
    Account* account = findAccount(accountId);
    if (account == nullptr || account->isPrivate() == makePrivate)
    {
        return;
    }
    account->setPrivate(makePrivate);
    accountsChanged = true;

    // A public account has no reason to keep people waiting.
    if (!makePrivate)
    {
        DynamicArray<int> requesters = getRequesterIds(accountId);
        for (std::size_t i = 0; i < requesters.size(); i++)
        {
            acceptRequest(accountId, requesters[i]);
        }
    }
}

void UserManager::deleteAccount(int accountId)
{
    Account* account = findAccount(accountId);
    if (account == nullptr)
    {
        return;
    }

    // 1. Tell everyone first, while the account still exists, so they can
    //    remove its posts, chats, memberships and notifications.
    events.publish(InteractionEvent(InteractionEvent::ACCOUNT_DELETED, accountId, -1, -1,
                                    "@" + account->getUsername()));

    // 2. Remove every relation that involves the account (so the other
    //    people's follower/following counts change too).
    for (std::size_t i = 0; i < relations.size();)
    {
        if (relations[i]->getFromId() == accountId || relations[i]->getToId() == accountId)
        {
            delete relations[i];
            relations.erase(relations.begin() + i);
            relationsChanged = true;
        }
        else
        {
            i++;
        }
    }

    // 3. Remove and delete the account itself.
    for (std::size_t i = 0; i < accounts.size(); i++)
    {
        if (accounts[i] == account)
        {
            accounts.erase(accounts.begin() + i);
            break;
        }
    }
    delete account;
    accountsChanged = true;
}

// ---------------------------------------------------------------------------
// Relations - small helpers
// ---------------------------------------------------------------------------

Relation* UserManager::findRelation(Relation::Kind kind, int fromId, int toId) const
{
    for (std::size_t i = 0; i < relations.size(); i++)
    {
        Relation* relation = relations[i];
        if (relation->getKind() == kind && relation->getFromId() == fromId && relation->getToId() == toId)
        {
            return relation;
        }
    }
    return nullptr;
}

void UserManager::addRelation(Relation::Kind kind, int fromId, int toId)
{
    if (findRelation(kind, fromId, toId) == nullptr)
    {
        relations.push_back(new Relation(kind, fromId, toId));
        relationsChanged = true;
    }
}

void UserManager::removeRelation(Relation::Kind kind, int fromId, int toId)
{
    for (std::size_t i = 0; i < relations.size(); i++)
    {
        Relation* relation = relations[i];
        if (relation->getKind() == kind && relation->getFromId() == fromId && relation->getToId() == toId)
        {
            delete relation;
            relations.erase(relations.begin() + i);
            relationsChanged = true;
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Follows and requests
// ---------------------------------------------------------------------------

bool UserManager::follow(int fromId, int toId)
{
    Account* target = findAccount(toId);
    if (target == nullptr || fromId == toId)
    {
        return false;
    }
    if (isBlockedEitherWay(fromId, toId))
    {
        ErrorState::report(ErrorState::VALIDATION, "You cannot follow this account.");
        return false;
    }
    if (isFollowing(fromId, toId))
    {
        return true;
    }

    // A5 + R6: a private account must accept a request first.
    if (target->isPrivate())
    {
        if (!hasRequested(fromId, toId))
        {
            // Asking again after a decline replaces the old declined request.
            removeRelation(Relation::DECLINED, fromId, toId);
            addRelation(Relation::REQUEST, fromId, toId);
            events.publish(InteractionEvent(InteractionEvent::FOLLOW_REQUESTED, fromId, toId, -1, ""));
        }
        return false;
    }

    addRelation(Relation::FOLLOW, fromId, toId);
    events.publish(InteractionEvent(InteractionEvent::FOLLOWED, fromId, toId, -1, ""));
    return true;
}

void UserManager::unfollow(int fromId, int toId)
{
    bool wasFollowing = isFollowing(fromId, toId);
    removeRelation(Relation::FOLLOW, fromId, toId);
    removeRelation(Relation::REQUEST, fromId, toId);
    if (wasFollowing)
    {
        events.publish(InteractionEvent(InteractionEvent::UNFOLLOWED, fromId, toId, -1, ""));
    }
}

void UserManager::removeFollower(int ownerId, int followerId)
{
    unfollow(followerId, ownerId);
}

void UserManager::acceptRequest(int ownerId, int requesterId)
{
    Relation* request = findRelation(Relation::REQUEST, requesterId, ownerId);
    if (request == nullptr)
    {
        return;
    }
    request->accept();   // the defined step: REQUEST -> FOLLOW (R6)
    relationsChanged = true;
    // The REQUESTER hears that the owner accepted (actor = owner).
    events.publish(InteractionEvent(InteractionEvent::REQUEST_ACCEPTED, ownerId, requesterId, -1, ""));
}

void UserManager::declineRequest(int ownerId, int requesterId)
{
    Relation* request = findRelation(Relation::REQUEST, requesterId, ownerId);
    if (request != nullptr)
    {
        request->decline();   // the defined step: REQUEST -> DECLINED (R6)
        relationsChanged = true;
        events.publish(InteractionEvent(InteractionEvent::REQUEST_DECLINED, ownerId, requesterId, -1, ""));
    }
}

bool UserManager::isFollowing(int fromId, int toId) const
{
    return findRelation(Relation::FOLLOW, fromId, toId) != nullptr;
}

bool UserManager::hasRequested(int fromId, int toId) const
{
    return findRelation(Relation::REQUEST, fromId, toId) != nullptr;
}

DynamicArray<int> UserManager::getFollowerIds(int accountId) const
{
    DynamicArray<int> ids;
    for (std::size_t i = 0; i < relations.size(); i++)
    {
        if (relations[i]->getKind() == Relation::FOLLOW && relations[i]->getToId() == accountId)
        {
            ids.push_back(relations[i]->getFromId());
        }
    }
    return ids;
}

DynamicArray<int> UserManager::getFollowingIds(int accountId) const
{
    DynamicArray<int> ids;
    for (std::size_t i = 0; i < relations.size(); i++)
    {
        if (relations[i]->getKind() == Relation::FOLLOW && relations[i]->getFromId() == accountId)
        {
            ids.push_back(relations[i]->getToId());
        }
    }
    return ids;
}

DynamicArray<int> UserManager::getRequesterIds(int accountId) const
{
    DynamicArray<int> ids;
    for (std::size_t i = 0; i < relations.size(); i++)
    {
        if (relations[i]->getKind() == Relation::REQUEST && relations[i]->getToId() == accountId)
        {
            ids.push_back(relations[i]->getFromId());
        }
    }
    return ids;
}

DynamicArray<int> UserManager::getDeclinedIds(int accountId) const
{
    DynamicArray<int> ids;
    for (std::size_t i = 0; i < relations.size(); i++)
    {
        if (relations[i]->getKind() == Relation::DECLINED && relations[i]->getToId() == accountId)
        {
            ids.push_back(relations[i]->getFromId());
        }
    }
    return ids;
}

int UserManager::countFollowers(int accountId) const
{
    return static_cast<int>(getFollowerIds(accountId).size());
}

int UserManager::countFollowing(int accountId) const
{
    return static_cast<int>(getFollowingIds(accountId).size());
}

// ---------------------------------------------------------------------------
// Block, mute, restrict
// ---------------------------------------------------------------------------

void UserManager::block(int fromId, int toId)
{
    if (fromId == toId || hasBlocked(fromId, toId))
    {
        return;
    }
    // Handbook section 7: any follow (or request) between them ends.
    removeRelation(Relation::FOLLOW, fromId, toId);
    removeRelation(Relation::FOLLOW, toId, fromId);
    removeRelation(Relation::REQUEST, fromId, toId);
    removeRelation(Relation::REQUEST, toId, fromId);
    removeRelation(Relation::DECLINED, fromId, toId);
    removeRelation(Relation::DECLINED, toId, fromId);
    addRelation(Relation::BLOCK, fromId, toId);
    events.publish(InteractionEvent(InteractionEvent::BLOCKED, fromId, toId, -1, ""));
}

void UserManager::unblock(int fromId, int toId)
{
    if (hasBlocked(fromId, toId))
    {
        removeRelation(Relation::BLOCK, fromId, toId);
        events.publish(InteractionEvent(InteractionEvent::UNBLOCKED, fromId, toId, -1, ""));
    }
}

void UserManager::setMuted(int fromId, int toId, bool mute)
{
    if (mute)
    {
        addRelation(Relation::MUTE, fromId, toId);
        events.publish(InteractionEvent(InteractionEvent::MUTED, fromId, toId, -1, ""));
    }
    else
    {
        removeRelation(Relation::MUTE, fromId, toId);
    }
}

void UserManager::setRestricted(int fromId, int toId, bool restrict)
{
    if (restrict)
    {
        addRelation(Relation::RESTRICT, fromId, toId);
        events.publish(InteractionEvent(InteractionEvent::RESTRICTED, fromId, toId, -1, ""));
    }
    else
    {
        removeRelation(Relation::RESTRICT, fromId, toId);
    }
}

bool UserManager::hasBlocked(int fromId, int toId) const
{
    return findRelation(Relation::BLOCK, fromId, toId) != nullptr;
}

bool UserManager::isBlockedEitherWay(int firstId, int secondId) const
{
    return hasBlocked(firstId, secondId) || hasBlocked(secondId, firstId);
}

bool UserManager::hasMuted(int fromId, int toId) const
{
    return findRelation(Relation::MUTE, fromId, toId) != nullptr;
}

bool UserManager::hasRestricted(int fromId, int toId) const
{
    return findRelation(Relation::RESTRICT, fromId, toId) != nullptr;
}
