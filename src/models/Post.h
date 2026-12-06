#pragma once

#include <cstdint>
#include <string>
#include "core/DynamicArray.h"

#include "core/PostPainter.h"
#include "core/Time.h"
#include "core/VideoClip.h"
#include "models/Account.h"
#include "models/Comment.h"
#include "models/Likeable.h"

// Post is the ABSTRACT BASE CLASS of every kind of post (handbook 6.2).
//
// Family (each in its own files):
//   Post
//    |- PhotoPost      one square picture (P1)
//    |- TextPost       a short text on a card (P2)
//    |- CarouselPost   up to five pictures, paged with operator[] (P3)
//    |- PollPost       a question with 2-4 options, one vote per user (P4)
//    |- NoticePost     a pinned campus notice (X2)
//    |- LostFoundPost  a lost or found item, Open -> Claimed (X4)
//    |- EventPost      a campus event with answers (X3)
//    |- AnonymousPost  an anonymous campus post (author never shown)
//    |- VideoPost      a short video, also shown as a reel (B1)
//
// OOP concepts:
// - INHERITANCE + CONSTRUCTOR CHAINING: every kind calls Post(...) first.
// - POLYMORPHISM: paint() is virtual, so a feed holds Post* pointers and
//   draws every kind in one loop without asking which kind it is (F1).
// - Likeable base (I1, I3): like list and count kept together.
// - COMPOSITION (I2): a post OWNS its top-level comments; its destructor
//   deletes them (and they delete their replies).
// - OPERATOR OVERLOADING (F1): operator< orders posts by time, so the feed
//   can sort them with the posts' own comparison.
// - VIRTUAL DESTRUCTOR: posts are deleted through Post* by the PostManager.
// - STATIC MEMBER: nextId, the next free post Id (saved in config.txt).
//
// Records refer to other records BY ID: authorId and groupId are Ids,
// never pointers.
class Post : public Likeable
{
public:
    static const std::uint8_t TAG_PHOTO = 1;
    static const std::uint8_t TAG_TEXT = 2;
    static const std::uint8_t TAG_CAROUSEL = 3;
    static const std::uint8_t TAG_POLL = 4;
    static const std::uint8_t TAG_NOTICE = 5;
    static const std::uint8_t TAG_LOST_FOUND = 6;
    static const std::uint8_t TAG_EVENT = 7;       // X3
    static const std::uint8_t TAG_ANONYMOUS = 8;   // anonymous campus post
    static const std::uint8_t TAG_VIDEO = 9;       // B1 video post / reel

    static const int MAX_CAPTION_LENGTH = 500;
    // posts.dat record layout: version 2 adds the P9 states (archived,
    // pinned to the profile) after the base fields; version 1 had none.
    static const int RECORD_VERSION = 2;
    static const int NO_GROUP = -1;

    ~Post() override;

    Post(const Post&) = delete;
    Post& operator=(const Post&) = delete;

    // --- Kind (pure virtual: every kind answers) ---
    virtual std::uint8_t getTypeTag() const = 0;
    virtual std::string getKindName() const = 0;   // "Photo", "Poll", ...
    virtual void paint(PostPainter& painter) const = 0;

    // --- Optional behaviour with a default ---
    virtual bool isPinned() const;                      // true for notices (X2: pinned above every FEED)
    // Anonymous campus posts: the author is NEVER shown in the interface
    // (the Id is still stored, so moderation, limits and account deletion work).
    virtual bool isAnonymous() const;
    // Anonymous posts hidden by moderation (reported, waiting for review).
    virtual bool isHiddenByModeration() const;
    // B1: the post's video, or nullptr for every kind except VideoPost.
    // (A virtual question, so screens never need to ask "which kind is it?")
    virtual const VideoClip* getVideo() const;
    virtual DynamicArray<std::string> getImageNames() const;   // pictures it uses
    virtual std::string getSearchText() const;          // text that search looks in
    virtual std::string getShortText() const;           // one line for lists and exports

    // --- Data ---
    int getId() const;
    int getAuthorId() const;
    int getGroupId() const;
    std::string getCaption() const;
    Time getCreatedAt() const;

    // Sample data only (SampleDataSeeder): dates a post in the past, so the
    // sample feed shows real time labels and streaks. Normal posts always
    // keep the time they were created.
    void setCreatedAt(const Time& time);

    // P5: only the owner may edit. Validated (length).
    virtual void setCaption(const std::string& newCaption);

    // P5: the permission is asked from the ACCOUNT polymorphically
    // (Account::canDeleteAnyPost), not decided by a screen.
    bool canBeEditedBy(const Account& account) const;
    bool canBeDeletedBy(const Account& account) const;

    // --- Comments (owned) ---
    void addComment(Comment* comment);           // takes ownership
    const DynamicArray<Comment*>& getComments() const;
    Comment* findComment(int commentId);         // searches replies too
    bool deleteComment(int commentId);           // deletes it and its replies
    int countComments() const;                   // comments + all replies
    // Comments, replies and likes of one account (a poll also drops the vote).
    virtual void removeEverythingBy(int accountId);

    // --- Actions only some kinds accept (POLYMORPHISM instead of type checks) ---
    // P4: a poll records the vote; X3: an event records (or changes) the RSVP;
    // every other kind refuses (returns false).
    virtual bool vote(int accountId, int option);
    // X4: a lost-and-found item may be claimed; every other kind refuses.
    virtual bool claim(int accountId);

    // --- P9: archive and pin (owner only; the PostManager checks the rules) ---
    // These are NOT the notice pin above (isPinned): a post pinned to its
    // author's PROFILE is shown first there, nothing else changes.
    // The states change only through these steps: archiving also unpins,
    // and an archived post cannot be pinned (pinToProfile returns false).
    bool isArchived() const;
    bool isPinnedToProfile() const;
    void archive();
    void unarchive();
    bool pinToProfile();
    void unpinFromProfile();

    // posts.dat: the PostManager says which record layout it is reading
    // (1 = an old file without the P9 states, 2 = current).
    static void setLoadingVersion(int version);

    // F1: earlier posts are "less than" later ones (ties broken by Id).
    bool operator<(const Post& other) const;

    // --- Serializable ---
    // The base part; each kind writes its own part after it.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

protected:
    // For a new post. Reports a validation error (ErrorState). (The derived class takes
    // the Id with takeNextId() after its own checks.)
    Post(int authorId, int groupId, const std::string& caption);
    // For loading.
    Post();

    // Gives the post the next free Id. Called LAST in each derived constructor.
    void takeNextId();

    // Shared check for caption-like texts.
    static void checkTextLength(const std::string& text, int maxLength, const std::string& what);

private:
    static int nextId;
    static int loadingVersion;   // posts.dat record layout being read

    int id;
    int authorId;
    int groupId;
    std::string caption;
    Time createdAt;
    bool archived;            // P9
    bool pinnedToProfile;     // P9
    DynamicArray<Comment*> comments;
};
