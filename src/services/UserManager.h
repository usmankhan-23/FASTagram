#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "core/EventHub.h"
#include "models/Account.h"
#include "models/Relation.h"
#include "services/FileManager.h"

// UserManager owns every account and every relation between accounts
// (follow, follow request, block, mute, restrict).
//
// Features: A1 sign up, A2 log in, A3 account kinds, A4 edit profile,
// A5 private account, A6 delete account, R2 follow, R3 people lists,
// R4 block/mute/restrict, R6 follow requests.
//
// OWNERSHIP (dynamic memory): every Account* and Relation* in the two
// lists below was created with "new" and belongs to this manager. It
// deletes them when an account or relation is removed, and in its
// destructor. Other classes may READ them through the pointers returned
// here but must never delete them. Copying the manager is forbidden.
//
// FILES: users.dat (accounts) and follows.dat (relations). When something
// changes, the manager marks the file changed; the Application saves
// changed files at the end of the frame and once more on exit (D1).
//
// EVENTS: important changes (sign-up, follow, block, ...) are published on
// the EventHub, so notifications and the activity log hear about them
// without this class knowing about either.
class UserManager
{
public:
    // follows.dat versions: 1 = relations without their own Id (older files),
    // 2 = each relation starts with its Id (current). Version 1 files are
    // still read, and are saved again as version 2.
    static const std::int32_t RELATIONS_FILE_VERSION = 2;

    explicit UserManager(EventHub& eventHub);
    ~UserManager();

    UserManager(const UserManager&) = delete;
    UserManager& operator=(const UserManager&) = delete;

    // --- Files ---
    // Each load returns false if the file does not exist yet (first run).
    // A damaged file reports a file error (ErrorState) (reported by the startup check, D3).
    bool loadAccounts(const FileManager& files);
    bool loadRelations(const FileManager& files);
    void saveAccounts(const FileManager& files);
    void saveRelations(const FileManager& files);
    bool haveAccountsChanged() const;
    bool haveRelationsChanged() const;

    // --- Accounts ---
    // A1: creates an account (kind = Account::TAG_...). Throws
    // validation error for any broken rule or a username/roll number
    // that is already taken. Returns the new account (still owned here).
    Account* signUp(std::uint8_t typeTag, const std::string& username,
                     const std::string& displayName, const std::string& password,
                     const std::string& rollNumberText);

    // A2: returns the Id of the account, or reports a validation error (ErrorState).
    int logIn(const std::string& username, const std::string& password);

    Account* findAccount(int accountId) const;              // nullptr if not found
    Account* findByUsername(const std::string& username) const;
    const DynamicArray<Account*>& getAccounts() const;
    std::string getDisplayName(int accountId) const;        // "Deleted account" if gone

    // A4: changes the profile; reports a validation error (ErrorState) (nothing changes then).
    void updateProfile(int accountId, const std::string& displayName,
                       const std::string& username, const std::string& bio);
    void changePassword(int accountId, const std::string& newPassword);
    void setAvatar(int accountId, const std::string& imageName);   // A4 ("" = initials)

    // A5: making an account public again accepts its pending requests.
    void setPrivate(int accountId, bool makePrivate);

    // A6: removes the account and all its relations. The ACCOUNT_DELETED
    // event is published FIRST, so the other managers remove its posts,
    // comments, chats, memberships and notifications.
    void deleteAccount(int accountId);

    // --- Follows (R2, R6) ---
    // Returns true if now following, false if a request was sent (private account).
    bool follow(int fromId, int toId);
    void unfollow(int fromId, int toId);              // also cancels a pending request
    void removeFollower(int ownerId, int followerId);
    void acceptRequest(int ownerId, int requesterId);
    void declineRequest(int ownerId, int requesterId);

    bool isFollowing(int fromId, int toId) const;
    bool hasRequested(int fromId, int toId) const;
    DynamicArray<int> getFollowerIds(int accountId) const;
    DynamicArray<int> getFollowingIds(int accountId) const;
    DynamicArray<int> getRequesterIds(int accountId) const;   // pending requests TO this account
    DynamicArray<int> getDeclinedIds(int accountId) const;    // requests this account declined
    int countFollowers(int accountId) const;
    int countFollowing(int accountId) const;

    // --- Block, mute, restrict (R4) ---
    // Blocking ends any follow or request between the two accounts.
    void block(int fromId, int toId);
    void unblock(int fromId, int toId);
    void setMuted(int fromId, int toId, bool mute);
    void setRestricted(int fromId, int toId, bool restrict);

    bool hasBlocked(int fromId, int toId) const;
    bool isBlockedEitherWay(int firstId, int secondId) const;
    bool hasMuted(int fromId, int toId) const;
    bool hasRestricted(int fromId, int toId) const;

private:
    Relation* findRelation(Relation::Kind kind, int fromId, int toId) const;
    void addRelation(Relation::Kind kind, int fromId, int toId);
    void removeRelation(Relation::Kind kind, int fromId, int toId);
    void checkUnique(const std::string& username, const std::string& rollNumberText,
                     int ignoreAccountId) const;

    EventHub& events;
    DynamicArray<Account*> accounts;
    DynamicArray<Relation*> relations;
    bool accountsChanged;
    bool relationsChanged;
};
