#include "services/AnalyticsManager.h"

#include <fstream>

#include "core/ErrorState.h"
#include "core/InteractionEvent.h"
#include "models/Account.h"
#include "models/Post.h"

static const std::int64_t SECONDS_PER_DAY = 24 * 60 * 60;

AnalyticsManager::AnalyticsManager(const PostManager& postManager, const UserManager& userManager,
                                   const SavedManager& savedManager)
    : posts(postManager),
      users(userManager),
      saved(savedManager),
      analyticsChanged(false)
{
}

AnalyticsManager::~AnalyticsManager()
{
    for (std::size_t i = 0; i < records.size(); i++)
    {
        delete records[i];
    }
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool AnalyticsManager::loadAnalytics(const FileManager& files, const Time& now)
{
    bool fileFound = files.fileExists("analytics.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;   // data from before analytics existed: nothing recorded yet
    }
    std::ifstream in(files.getFilePath("analytics.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open analytics.dat.");
        return false;
    }
    std::int32_t version = 0;
    int count = files.readHeader(in, ANALYTICS_FILE_VERSION, version);
    if (ErrorState::hasError())
    {
        return false;
    }
    Time oldestKept = now.minus(KEEP_DAYS * SECONDS_PER_DAY);
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (ErrorState::hasError())
        {
            return false;
        }
        if (tag != AnalyticsRecord::TAG_RECORD)
        {
            ErrorState::report(ErrorState::FILE, "analytics.dat: unknown record type " + std::to_string(tag) + ".");
            return false;
        }
        AnalyticsRecord* record = new AnalyticsRecord();
        files.readRecordInto(bytes, *record, "analytics.dat");
        if (ErrorState::hasError())
        {
            delete record;
            return false;
        }
        // Too old, or about a post / account that no longer exists (e.g.
        // after restoring an older posts.dat): left out, and the file is
        // written again without it.
        bool postGone = record->getPostId() != -1 && posts.findPost(record->getPostId()) == nullptr;
        bool accountGone = users.findAccount(record->getOwnerId()) == nullptr ||
                           users.findAccount(record->getActorId()) == nullptr;
        if (record->getTime() < oldestKept || postGone || accountGone)
        {
            delete record;
            analyticsChanged = true;
            continue;
        }
        records.push_back(record);
    }
    return true;
}

void AnalyticsManager::saveAnalytics(const FileManager& files)
{
    std::ofstream out(files.getTempFilePath("analytics.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(records.size()), ANALYTICS_FILE_VERSION);
    // The MANAGER writes each record's type tag; the record writes the rest.
    for (std::size_t i = 0; i < records.size(); i++)
    {
        files.writeRecord(out, AnalyticsRecord::TAG_RECORD, *records[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write analytics.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;
    }
    files.replaceWithTempFile("analytics.dat");
    if (ErrorState::hasError())
    {
        return;
    }
    analyticsChanged = false;
}

bool AnalyticsManager::haveAnalyticsChanged() const
{
    return analyticsChanged;
}

// ---------------------------------------------------------------------------
// Recording
// ---------------------------------------------------------------------------

void AnalyticsManager::addRecord(AnalyticsRecord* record)
{
    records.push_back(record);
    if (static_cast<int>(records.size()) > MAX_RECORDS)
    {
        delete records[0];   // the oldest goes first
        records.erase(records.begin());
    }
    analyticsChanged = true;
}

// Was the same thing recorded less than VIEW_REPEAT_SECONDS ago? The list
// is oldest first, so the search goes backwards and stops at the first
// record that is too old - usually after a few steps.
bool AnalyticsManager::seenRecently(AnalyticsRecord::Kind kind, int actorId, int ownerId, int postId,
                                    const Time& now) const
{
    for (std::size_t i = records.size(); i > 0; i--)
    {
        const AnalyticsRecord& record = *records[i - 1];
        if (now - record.getTime() >= VIEW_REPEAT_SECONDS)
        {
            return false;
        }
        if (record.getKind() == kind && record.getActorId() == actorId && record.getOwnerId() == ownerId &&
            record.getPostId() == postId)
        {
            return true;
        }
    }
    return false;
}

int AnalyticsManager::authorOf(int postId) const
{
    Post* post = posts.findPost(postId);
    return post == nullptr ? -1 : post->getAuthorId();
}

bool AnalyticsManager::recordView(int viewerId, int postId, AnalyticsRecord::Source source, const Time& now)
{
    int ownerId = authorOf(postId);
    if (viewerId <= 0 || ownerId <= 0 || viewerId == ownerId || users.findAccount(viewerId) == nullptr)
    {
        return false;
    }
    if (seenRecently(AnalyticsRecord::VIEW, viewerId, ownerId, postId, now))
    {
        return false;
    }
    addRecord(new AnalyticsRecord(AnalyticsRecord::VIEW, viewerId, ownerId, postId, source, now));
    return true;
}

bool AnalyticsManager::recordProfileVisit(int viewerId, int ownerId, const Time& now)
{
    if (viewerId <= 0 || ownerId <= 0 || viewerId == ownerId || users.findAccount(viewerId) == nullptr ||
        users.findAccount(ownerId) == nullptr)
    {
        return false;
    }
    if (seenRecently(AnalyticsRecord::PROFILE_VISIT, viewerId, ownerId, -1, now))
    {
        return false;
    }
    addRecord(new AnalyticsRecord(AnalyticsRecord::PROFILE_VISIT, viewerId, ownerId, -1,
                                  AnalyticsRecord::NO_SOURCE, now));
    return true;
}

// The listener half: likes, comments, shares, saves and follows arrive as
// events from the managers that did them.
void AnalyticsManager::onEvent(const InteractionEvent& event)
{
    int actor = event.getActorId();
    int postId = event.getPostId();
    Time when = event.getTime();
    AnalyticsRecord::Kind kind = AnalyticsRecord::VIEW;
    int ownerId = -1;
    int recordPostId = -1;

    switch (event.getKind())
    {
    case InteractionEvent::LIKED:
        kind = AnalyticsRecord::LIKE;
        ownerId = authorOf(postId);
        recordPostId = postId;
        break;
    case InteractionEvent::COMMENTED:
    case InteractionEvent::REPLIED:
        // A reply's event names the person replied to; the post's author is
        // the creator it counts for.
        kind = AnalyticsRecord::COMMENT;
        ownerId = authorOf(postId);
        recordPostId = postId;
        break;
    case InteractionEvent::POST_SHARED:
        kind = AnalyticsRecord::SHARE;
        ownerId = authorOf(postId);
        recordPostId = postId;
        break;
    case InteractionEvent::POST_SAVED:
        kind = AnalyticsRecord::SAVE;
        ownerId = authorOf(postId);
        recordPostId = postId;
        break;
    case InteractionEvent::FOLLOWED:
        kind = AnalyticsRecord::FOLLOW;
        ownerId = event.getTargetAccountId();
        break;
    case InteractionEvent::REQUEST_ACCEPTED:
        // The OWNER accepted: the requester (the target) now follows them.
        kind = AnalyticsRecord::FOLLOW;
        ownerId = actor;
        actor = event.getTargetAccountId();
        break;
    case InteractionEvent::UNFOLLOWED:
        kind = AnalyticsRecord::UNFOLLOW;
        ownerId = event.getTargetAccountId();
        break;
    case InteractionEvent::POST_DELETED:
        removeWhere(postId, -1);
        return;
    case InteractionEvent::ACCOUNT_DELETED:
        removeWhere(-1, actor);
        return;
    default:
        return;   // other events are not creator activity
    }

    if (actor <= 0 || ownerId <= 0 || actor == ownerId)
    {
        return;   // your own likes and comments do not count as reach
    }
    addRecord(new AnalyticsRecord(kind, actor, ownerId, recordPostId, AnalyticsRecord::NO_SOURCE, when));
}

// postId != -1: every record about that post. accountId != -1: every
// record where the account is the viewer/actor OR the creator.
void AnalyticsManager::removeWhere(int postId, int accountId)
{
    for (std::size_t i = records.size(); i > 0; i--)
    {
        const AnalyticsRecord& record = *records[i - 1];
        bool matches = (postId != -1 && record.getPostId() == postId) ||
                       (accountId != -1 && (record.getActorId() == accountId || record.getOwnerId() == accountId));
        if (matches)
        {
            delete records[i - 1];
            records.erase(records.begin() + (i - 1));
            analyticsChanged = true;
        }
    }
}

// ---------------------------------------------------------------------------
// Reports
// ---------------------------------------------------------------------------

// Adds "id" to the list unless it is already there (no std::set here).
static void addOnce(DynamicArray<int>& list, int id)
{
    for (std::size_t i = 0; i < list.size(); i++)
    {
        if (list[i] == id)
        {
            return;
        }
    }
    list.push_back(id);
}

CreatorStats AnalyticsManager::getCreatorStats(int ownerId, int periodDays, const Time& now) const
{
    CreatorStats stats;
    if (periodDays < 1)
    {
        periodDays = 1;
    }
    if (periodDays > KEEP_DAYS / 2)
    {
        periodDays = KEEP_DAYS / 2;
    }
    stats.periodDays = periodDays;

    // Days are CALENDAR days: "the last 7 days" = today and the 6 before.
    int today = now.getDayNumber();
    int firstDay = today - periodDays + 1;
    int firstPreviousDay = firstDay - periodDays;

    for (int d = 0; d < periodDays; d++)
    {
        stats.dailyViews.push_back(0);
        stats.dailyEngagements.push_back(0);
        int year = 0, month = 0, day = 0, hour = 0, minute = 0;
        now.minus(static_cast<std::int64_t>(periodDays - 1 - d) * SECONDS_PER_DAY)
            .toLocalParts(year, month, day, hour, minute);
        stats.dayLabels.push_back(std::to_string(day));
    }

    int hourCounts[24] = { 0 };
    DynamicArray<int> viewers;
    for (std::size_t i = 0; i < records.size(); i++)
    {
        const AnalyticsRecord& record = *records[i];
        if (record.getOwnerId() != ownerId)
        {
            continue;
        }
        int recordDay = record.getTime().getDayNumber();
        if (recordDay > today)
        {
            continue;   // a clock that was set back: ignored, never counted twice
        }
        if (recordDay >= firstPreviousDay && recordDay < firstDay)
        {
            if (record.getKind() == AnalyticsRecord::VIEW)
            {
                stats.previousViews++;
            }
            else if (record.isEngagement())
            {
                stats.previousEngagements++;
            }
            else if (record.getKind() == AnalyticsRecord::PROFILE_VISIT)
            {
                stats.previousProfileVisits++;
            }
            continue;
        }
        if (recordDay < firstDay)
        {
            continue;
        }

        int index = recordDay - firstDay;
        switch (record.getKind())
        {
        case AnalyticsRecord::VIEW:
            stats.views++;
            stats.dailyViews[index]++;
            stats.viewsBySource[record.getSource()]++;
            addOnce(viewers, record.getActorId());
            if (users.isFollowing(record.getActorId(), ownerId))
            {
                stats.viewsFromFollowers++;
            }
            else
            {
                stats.viewsFromOthers++;
            }
            break;
        case AnalyticsRecord::PROFILE_VISIT: stats.profileVisits++; break;
        case AnalyticsRecord::LIKE:          stats.likes++; break;
        case AnalyticsRecord::COMMENT:       stats.comments++; break;
        case AnalyticsRecord::SHARE:         stats.shares++; break;
        case AnalyticsRecord::SAVE:          stats.saves++; break;
        case AnalyticsRecord::FOLLOW:        stats.newFollowers++; break;
        case AnalyticsRecord::UNFOLLOW:      stats.lostFollowers++; break;
        }
        if (record.isEngagement())
        {
            stats.dailyEngagements[index]++;
        }
        if (record.getKind() != AnalyticsRecord::UNFOLLOW)
        {
            int year = 0, month = 0, day = 0, hour = 0, minute = 0;
            record.getTime().toLocalParts(year, month, day, hour, minute);
            hourCounts[hour]++;
        }
    }

    stats.engagements = stats.likes + stats.comments + stats.shares + stats.saves;
    stats.uniqueViewers = static_cast<int>(viewers.size());
    if (stats.views > 0)
    {
        stats.engagementRate = (stats.engagements * 100.0f) / stats.views;
    }
    for (int h = 0; h < 24; h++)
    {
        if (hourCounts[h] > 0 && (stats.busiestHour == -1 || hourCounts[h] > hourCounts[stats.busiestHour]))
        {
            stats.busiestHour = h;
        }
    }

    // Audience: each different viewer counted once, by account type.
    for (std::size_t i = 0; i < viewers.size(); i++)
    {
        Account* viewer = users.findAccount(viewers[i]);
        if (viewer == nullptr)
        {
            continue;
        }
        std::string type = viewer->getTypeName();
        bool found = false;
        for (std::size_t t = 0; t < stats.audienceTypes.size(); t++)
        {
            if (stats.audienceTypes[t] == type)
            {
                stats.audienceCounts[t]++;
                found = true;
            }
        }
        if (!found)
        {
            stats.audienceTypes.push_back(type);
            stats.audienceCounts.push_back(1);
        }
    }

    fillCurrentTotals(ownerId, stats);
    fillTopPosts(ownerId, firstDay, today, stats);
    return stats;
}

void AnalyticsManager::fillCurrentTotals(int ownerId, CreatorStats& stats) const
{
    stats.followerCount = users.countFollowers(ownerId);
    const DynamicArray<Post*>& all = posts.getAllPosts();
    for (std::size_t i = 0; i < all.size(); i++)
    {
        // The same posts the profile counts (PostManager::countPostsBy):
        // no study-group, archived or anonymous posts, so "All time" and
        // the profile's "Posts" number always agree.
        if (all[i]->getAuthorId() != ownerId || all[i]->getGroupId() != Post::NO_GROUP ||
            all[i]->isArchived() || all[i]->isAnonymous())
        {
            continue;
        }
        stats.postCount++;
        stats.totalLikes += all[i]->getLikeCount();
        stats.totalComments += all[i]->countComments();
        stats.totalSaves += saved.countSavesOf(all[i]->getId());
    }
}

// The period's best posts: views + engagements on each post of the owner
// in the period, highest first (a tie goes to the newer post).
void AnalyticsManager::fillTopPosts(int ownerId, int firstDay, int lastDay, CreatorStats& stats) const
{
    DynamicArray<int> ids;
    DynamicArray<int> views;
    DynamicArray<int> engagements;
    for (std::size_t i = 0; i < records.size(); i++)
    {
        const AnalyticsRecord& record = *records[i];
        if (record.getOwnerId() != ownerId || record.getPostId() == -1)
        {
            continue;
        }
        if (record.getKind() != AnalyticsRecord::VIEW && !record.isEngagement())
        {
            continue;
        }
        int recordDay = record.getTime().getDayNumber();
        if (recordDay < firstDay || recordDay > lastDay || posts.findPost(record.getPostId()) == nullptr)
        {
            continue;
        }
        std::size_t place = ids.size();
        for (std::size_t p = 0; p < ids.size(); p++)
        {
            if (ids[p] == record.getPostId())
            {
                place = p;
            }
        }
        if (place == ids.size())
        {
            ids.push_back(record.getPostId());
            views.push_back(0);
            engagements.push_back(0);
        }
        if (record.getKind() == AnalyticsRecord::VIEW)
        {
            views[place]++;
        }
        else
        {
            engagements[place]++;
        }
    }
    // Insertion sort, highest score first.
    for (std::size_t i = 1; i < ids.size(); i++)
    {
        std::size_t j = i;
        while (j > 0)
        {
            int score = views[j] + engagements[j];
            int before = views[j - 1] + engagements[j - 1];
            if (score < before || (score == before && ids[j] < ids[j - 1]))
            {
                break;
            }
            int keepId = ids[j];
            ids[j] = ids[j - 1];
            ids[j - 1] = keepId;
            int keepViews = views[j];
            views[j] = views[j - 1];
            views[j - 1] = keepViews;
            int keepEngagements = engagements[j];
            engagements[j] = engagements[j - 1];
            engagements[j - 1] = keepEngagements;
            j--;
        }
    }
    for (std::size_t i = 0; i < ids.size() && static_cast<int>(i) < TOP_POST_COUNT; i++)
    {
        stats.topPostIds.push_back(ids[i]);
        stats.topPostViews.push_back(views[i]);
        stats.topPostEngagements.push_back(engagements[i]);
    }
}

PostStats AnalyticsManager::getPostStats(int postId) const
{
    PostStats stats;
    Post* post = posts.findPost(postId);
    if (post == nullptr)
    {
        return stats;
    }
    DynamicArray<int> viewers;
    for (std::size_t i = 0; i < records.size(); i++)
    {
        const AnalyticsRecord& record = *records[i];
        if (record.getPostId() != postId)
        {
            continue;
        }
        if (record.getKind() == AnalyticsRecord::VIEW)
        {
            stats.views++;
            stats.viewsBySource[record.getSource()]++;
            addOnce(viewers, record.getActorId());
        }
        else if (record.getKind() == AnalyticsRecord::SHARE)
        {
            stats.shares++;
        }
    }
    stats.uniqueViewers = static_cast<int>(viewers.size());
    stats.likes = post->getLikeCount();
    stats.comments = post->countComments();
    stats.saves = saved.countSavesOf(postId);
    if (stats.views > 0)
    {
        int engaged = stats.likes + stats.comments + stats.shares + stats.saves;
        stats.engagementRate = (engaged * 100.0f) / stats.views;
    }
    return stats;
}

// ---------------------------------------------------------------------------
// Signals for recommendations
// ---------------------------------------------------------------------------

bool AnalyticsManager::hasViewed(int viewerId, int postId) const
{
    for (std::size_t i = 0; i < records.size(); i++)
    {
        if (records[i]->getKind() == AnalyticsRecord::VIEW && records[i]->getActorId() == viewerId &&
            records[i]->getPostId() == postId)
        {
            return true;
        }
    }
    return false;
}

DynamicArray<int> AnalyticsManager::getViewedPostIds(int viewerId) const
{
    DynamicArray<int> ids;
    for (std::size_t i = records.size(); i > 0; i--)
    {
        const AnalyticsRecord& record = *records[i - 1];
        if (record.getKind() == AnalyticsRecord::VIEW && record.getActorId() == viewerId)
        {
            addOnce(ids, record.getPostId());
        }
    }
    return ids;
}

int AnalyticsManager::countEngagementsWith(int actorId, int ownerId) const
{
    int count = 0;
    for (std::size_t i = 0; i < records.size(); i++)
    {
        if (records[i]->isEngagement() && records[i]->getActorId() == actorId && records[i]->getOwnerId() == ownerId)
        {
            count++;
        }
    }
    return count;
}

int AnalyticsManager::countViewsOf(int postId) const
{
    int count = 0;
    for (std::size_t i = 0; i < records.size(); i++)
    {
        if (records[i]->getKind() == AnalyticsRecord::VIEW && records[i]->getPostId() == postId)
        {
            count++;
        }
    }
    return count;
}

int AnalyticsManager::countRecords() const
{
    return static_cast<int>(records.size());
}

const DynamicArray<AnalyticsRecord*>& AnalyticsManager::getRecords() const
{
    return records;
}
