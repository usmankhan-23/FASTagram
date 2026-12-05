#pragma once

#include <cstdint>
#include <istream>
#include <ostream>
#include <string>

#include "core/PasswordHasher.h"
#include "core/Serializable.h"
#include "core/Time.h"

// Account is the ABSTRACT BASE CLASS of every user account (features A1-A7).
//
// Family (each in its own files):
//   Account
//    |- StudentAccount   (has a roll number, X1)
//    |- FacultyAccount   (has a department)
//    |- SocietyAccount   (a student society page, X5)
//    |- AdminAccount     (may delete any post)
//    |- BotAccount       (the practice partner that replies in chats, M6)
//
// OOP concepts:
// - ENCAPSULATION: all data is private. It can only change through the
//   validated setters below, which throw a validation error when a rule
//   is broken (A1, A4). So no screen can ever create or edit an invalid account.
// - CONSTRUCTOR establishing INVARIANTS: a new account is created with a
//   username, display name and password that are all checked.
// - INHERITANCE + CONSTRUCTOR CHAINING (A3): each derived class calls this
//   constructor first, then sets up its own part.
// - POLYMORPHISM: permission questions (canPostNotice, canDeleteAnyPost)
//   are virtual; each kind of account answers in its own way, so the rest
//   of the program never needs a chain of "if it is an Admin..." checks.
// - ABSTRACT CLASS: getTypeTag() and getTypeName() are pure virtual, so
//   only the five real kinds can be created.
// - SERIALIZABLE (D1): every account writes and reads itself in users.dat.
// - STATIC MEMBER: nextId is the next free account Id, shared by the whole
//   class (no global variable). It is saved in config.txt.
class Account : public Serializable
{
public:
    // The one-byte type tags written in front of each record in users.dat.
    static const std::uint8_t TAG_STUDENT = 1;
    static const std::uint8_t TAG_FACULTY = 2;
    static const std::uint8_t TAG_SOCIETY = 3;
    static const std::uint8_t TAG_ADMIN = 4;
    static const std::uint8_t TAG_BOT = 5;

    // Rules (checked by the setters).
    static const int MIN_USERNAME_LENGTH = 3;
    static const int MAX_USERNAME_LENGTH = 20;
    static const int MAX_DISPLAY_NAME_LENGTH = 30;
    static const int MIN_PASSWORD_LENGTH = 6;
    static const int MAX_PASSWORD_LENGTH = 64;
    static const int MAX_BIO_LENGTH = 150;

    // VIRTUAL DESTRUCTOR: accounts are deleted through Account* pointers
    // by the UserManager, so the derived destructor must run too.
    virtual ~Account();

    // Accounts are never copied (the UserManager owns exactly one of each).
    Account(const Account&) = delete;
    Account& operator=(const Account&) = delete;

    // --- Kind of account (A3) ---
    virtual std::uint8_t getTypeTag() const = 0;
    virtual std::string getTypeName() const = 0;    // "Student", "Faculty", ...
    virtual bool canPostNotice() const;              // X2: Faculty, Society, Admin
    virtual bool canDeleteAnyPost() const;           // P5: Admin
    virtual std::string getRollNumberText() const;   // "" unless a Student
    virtual std::string getDetailLine() const;       // shown on the profile, e.g. "Student - i26-1234"

    // X5: a society account has a member list and its own page (screen 12).
    virtual bool hasSocietyPage() const;

    // M6: the practice-partner bot answers messages by itself.
    virtual bool repliesAutomatically() const;
    virtual std::string makeReply(const std::string& message) const;

    // --- Data (const getters) ---
    int getId() const;
    std::string getUsername() const;
    std::string getDisplayName() const;
    std::string getBio() const;
    bool isPrivate() const;
    Time getCreatedAt() const;
    std::string getAvatarName() const;   // "" = draw the initials instead

    // A5 + R4: THE visibility rule for this account's content, written once
    // here on the account. Its posts are shown to the owner, to everyone if
    // the account is public, and only to approved followers if it is private.
    // (The VisibilityRule service adds the block check and passes in whether
    // the viewer follows, which this class cannot know by itself.)
    bool showsContentTo(int viewerId, bool viewerFollows) const;

    // --- Validated setters (each reports a validation error (ErrorState)) ---
    void setUsername(const std::string& newUsername);
    void setDisplayName(const std::string& newDisplayName);
    void setBio(const std::string& newBio);
    void setPassword(const std::string& newPassword);   // stores a salted hash, never the password
    void setPrivate(bool makePrivate);
    void setAvatarName(const std::string& imageName);   // e.g. "avatars/avatar_3.png"

    // A2: true if "password" is this account's password.
    bool checkPassword(const std::string& password) const;

    // A2 + B6: the full answer of the check, including a DAMAGED record that
    // cannot be checked at all (see PasswordHasher).
    PasswordHasher::Result verifyPassword(const std::string& password) const;

    // B6: true if the stored record is an old FNV-1a hash (or an older
    // PBKDF2 setting) that should be replaced by a current record.
    bool needsPasswordUpgrade() const;

    // B6 migration: stores a NEW salt and a current PBKDF2 record for a
    // password that verifyPassword() has just accepted. The password rules
    // are not checked again (the account already uses this password).
    // Reports an error (ErrorState) and keeps the old record on failure.
    void upgradePasswordRecord(const std::string& verifiedPassword);

    // --- Serializable (D1) ---
    // Writes/reads the base part; derived classes add their own part after it.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    // --- Next free Id (static) ---
    static int getNextId();
    static void setNextId(int id);

    // The rules as separate checks, so a form can test a value before
    // trying to create an account. Each reports a validation error (ErrorState).
    static std::string cleanUsername(const std::string& username);   // checks + makes lowercase
    static void checkDisplayName(const std::string& displayName);
    static void checkPasswordRule(const std::string& password);

protected:
    // Used by derived classes when the user signs up: checks everything
    // and gives the account the next free Id.
    Account(const std::string& username, const std::string& displayName,
            const std::string& password);

    // Used by the AccountFactory when LOADING: an empty account that is
    // then filled by read(). read() checks the rules again, so a loaded
    // account is as valid as a new one.
    Account();

private:
    // A new random salt + PBKDF2 record (used by setPassword and the upgrade).
    void storeNewPasswordRecord(const std::string& password);

    static int nextId;

    int id;
    std::string username;
    std::string displayName;
    std::string bio;
    std::string passwordSalt;
    std::string passwordHash;
    bool privateAccount;
    Time createdAt;
    std::string avatarName;
};
