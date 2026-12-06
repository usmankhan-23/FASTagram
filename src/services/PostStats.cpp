#include "services/PostStats.h"

PostStats::PostStats()
    : views(0),
      uniqueViewers(0),
      likes(0),
      comments(0),
      shares(0),
      saves(0),
      engagementRate(0.0f)
{
    for (int i = 0; i < AnalyticsRecord::SOURCE_COUNT; i++)
    {
        viewsBySource[i] = 0;
    }
}
