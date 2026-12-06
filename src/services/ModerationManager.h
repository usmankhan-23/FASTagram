#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "core/Time.h"
#include "models/AnonymousPost.h"
#include "models/ModerationStanding.h"
#include "models/PostReport.h"
#include "services/FileManager.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "services/VisibilityRule.h"

// ModerationManager - anonymous campus posts and the moderation around them.
//
// POSTING ANONYMOUSLY (abuse prevention, checked in this order):
//   - an account banned after repeated removals may not post anonymously;
//   - at most MAX_ANONYMOUS_PER_DAY anonymous posts in 24 hours;
//   - no @mentions (no targeting people), no e-mail addresses or phone
//     numbers (no doxxing), and none of the blocked words.
//
// REPORTING (any post, not your own, once per person per post):
//   - a report is stored in moderation.dat and listed in reports.txt;
//   - an ANONYMOUS post with AUTO_HIDE_REPORTS reports from different people
//     is hidden at once (its author is told) until an admin reviews it.
//
// REVIEW (admins only - Account::canDeleteAnyPost):
//   - approve: the reports are closed and the post is shown again (an
//     approved anonymous post is not hidden automatically any more);
//   - remove: the post is deleted, the author gets a strike and is told;
//     BAN_AFTER_STRIKES strikes ban the account from anonymous posting.
//   Admins see who wrote a reported anonymous post (accountability); no
//   one else ever does.
//
// OWNERSHIP: every PostReport* and ModerationStanding* is created with "new"
// and deleted here. LISTENS for POST_DELETED and ACCOUNT_DELETED.
class ModerationManager : public InteractionListener
{
public:
    static const std::int32_t MODERATION_FILE_VERSION = 1;
    static const int AUTO_HIDE_REPORTS = 3;
    static const int MAX_ANONYMOUS_PER_DAY = 3;
    static const int ANY_TOPIC = -1;

    ModerationManager(EventHub& eventHub, PostManager& postManager, const UserManager& userManager,
                      const VisibilityRule& visibilityRule);
    ~ModerationManager() override;
    ModerationManager(const ModerationManager&) = delete;
    ModerationManager& operator=(const ModerationManager&) = delete;

    // --- Files ---
    bool loadModeration(const FileManager& files);   // false (no error) if there is no moderation.dat
    void saveModeration(const FileManager& files);   // also rewrites reports.txt
    bool haveModerationChanged() const;

    // --- Anonymous posts ---
    AnonymousPost* postAnonymously(int authorId, const std::string& text, int topic, const Time& now);
    int countAnonymousPostsToday(int authorId, const Time& now) const;
    bool isBannedFromAnonymous(int accountId) const;
    int getStrikes(int accountId) const;
    // The board: anonymous posts the viewer may see, newest first.
    DynamicArray<Post*> getAnonymousBoard(int viewerId, int topic) const;
    // The text rules alone (empty = fine), so the screen can explain early.
    static std::string findTextProblem(const std::string& text);

    // --- Reports ---
    bool reportPost(int postId, int reporterId, int reason, const std::string& note, const Time& now);
    bool hasReported(int postId, int reporterId) const;
    int countReports(int postId) const;

    // --- Review (admins only; others get an empty list or a validation error) ---
    DynamicArray<int> getReviewQueue(int adminId) const;   // hidden posts first, then most reported
    DynamicArray<PostReport*> getReportsFor(int postId, int adminId) const;
    void approvePost(int postId, int adminId);
    void removePost(int postId, int adminId);
    void liftBan(int accountId, int adminId);

    void onEvent(const InteractionEvent& event) override;

private:
    bool isAdmin(int accountId) const;
    ModerationStanding* findStanding(int accountId) const;
    void closeReportsFor(int postId);
    void writeReportsText(const FileManager& files) const;

    EventHub& events;
    PostManager& posts;
    const UserManager& users;
    const VisibilityRule& visibility;
    DynamicArray<PostReport*> reports;
    DynamicArray<ModerationStanding*> standings;
    bool moderationChanged;
};
