#include "services/CreatorStats.h"

CreatorStats::CreatorStats()
    : periodDays(0),
      views(0),
      uniqueViewers(0),
      profileVisits(0),
      likes(0),
      comments(0),
      shares(0),
      saves(0),
      engagements(0),
      newFollowers(0),
      lostFollowers(0),
      engagementRate(0.0f),
      previousViews(0),
      previousEngagements(0),
      previousProfileVisits(0),
      followerCount(0),
      postCount(0),
      totalLikes(0),
      totalComments(0),
      totalSaves(0),
      viewsFromFollowers(0),
      viewsFromOthers(0),
      busiestHour(-1)
{
    for (int i = 0; i < AnalyticsRecord::SOURCE_COUNT; i++)
    {
        viewsBySource[i] = 0;
    }
}

int CreatorStats::changePercent(int before, int now)
{
    if (before == 0)
    {
        return now == 0 ? 0 : 100;
    }
    return ((now - before) * 100) / before;
}
