#pragma once

#include <cstdint>

#include "core/DynamicArray.h"
#include "core/InteractionListener.h"
#include "core/Time.h"
#include "models/AnalyticsRecord.h"
#include "services/CreatorStats.h"
#include "services/FileManager.h"
#include "services/PostManager.h"
#include "services/PostStats.h"
#include "services/SavedManager.h"
#include "services/UserManager.h"

// AnalyticsManager - creator analytics, built ONLY from activity that was
// really recorded on this computer (nothing is estimated or invented).
//
// WHAT IS RECORDED (as AnalyticsRecord objects in analytics.dat):
//   - VIEWS: the screens report them (recordView): a feed card that was on
//     screen, a post page opened, a reel shown. The same person viewing the
//     same post again within VIEW_REPEAT_SECONDS counts once, and nobody's
//     views of their OWN posts count.
//   - PROFILE VISITS: recordProfileVisit, the same 30-minute rule.
//   - LIKES, COMMENTS, SHARES, SAVES, FOLLOWS, UNFOLLOWS: this class is an
//     InteractionListener (the same listener arrangement as notifications
//     and the activity log), so it hears them from the managers that do
//     the work - no screen has to remember to report them.
//
// HOW LONG: records older than KEEP_DAYS are dropped when the file loads,
// and at most MAX_RECORDS are kept (the oldest go first), so the file
// cannot grow without limit.
//
// INTEGRATION (handbook section 7): a deleted post's records go with it; a
// deleted account's records (as viewer or as creator) go with it.
//
// OWNERSHIP: every AnalyticsRecord* is created with "new" and deleted here
// (when it is pruned, when its post/account goes, and in the destructor).
class AnalyticsManager : public InteractionListener
{
public:
    static const std::int32_t ANALYTICS_FILE_VERSION = 1;
    static const std::int64_t VIEW_REPEAT_SECONDS = 30 * 60;
    static const int KEEP_DAYS = 90;
    static const int MAX_RECORDS = 20000;
    static const int TOP_POST_COUNT = 5;

    AnalyticsManager(const PostManager& postManager, const UserManager& userManager,
                     const SavedManager& savedManager);
    ~AnalyticsManager() override;
    AnalyticsManager(const AnalyticsManager&) = delete;
    AnalyticsManager& operator=(const AnalyticsManager&) = delete;

    // --- Files ---
    bool loadAnalytics(const FileManager& files, const Time& now);   // false (no error) if no file yet
    void saveAnalytics(const FileManager& files);
    bool haveAnalyticsChanged() const;

    // --- Recording (called by screens) ---
    // Returns true if a new view was recorded (false: own post, unknown
    // post, or the same person saw it less than 30 minutes ago).
    bool recordView(int viewerId, int postId, AnalyticsRecord::Source source, const Time& now);
    bool recordProfileVisit(int viewerId, int ownerId, const Time& now);

    // --- Reports (for the owner only; the screens only open them for "me") ---
    // periodDays: 7 or 28 (anything from 1 to KEEP_DAYS / 2 works).
    CreatorStats getCreatorStats(int ownerId, int periodDays, const Time& now) const;
    PostStats getPostStats(int postId) const;

    // --- Signals for the RecommendationEngine ---
    bool hasViewed(int viewerId, int postId) const;
    DynamicArray<int> getViewedPostIds(int viewerId) const;      // each Id once, newest first
    // How often "actorId" liked, commented, shared or saved posts of "ownerId".
    int countEngagementsWith(int actorId, int ownerId) const;
    int countViewsOf(int postId) const;

    int countRecords() const;
    const DynamicArray<AnalyticsRecord*>& getRecords() const;   // for tests

    void onEvent(const InteractionEvent& event) override;

private:
    void addRecord(AnalyticsRecord* record);
    bool seenRecently(AnalyticsRecord::Kind kind, int actorId, int ownerId, int postId, const Time& now) const;
    void removeWhere(int postId, int accountId);
    int authorOf(int postId) const;   // -1 if the post is gone
    void fillCurrentTotals(int ownerId, CreatorStats& stats) const;
    void fillTopPosts(int ownerId, int firstDay, int lastDay, CreatorStats& stats) const;   // calendar day numbers

    const PostManager& posts;
    const UserManager& users;
    const SavedManager& saved;
    DynamicArray<AnalyticsRecord*> records;   // OWNED, oldest first
    bool analyticsChanged;
};
