#pragma once

#include "models/AnalyticsRecord.h"

// PostStats - a snapshot of ONE post's numbers, made by
// AnalyticsManager::getPostStats() for the post's author (the strip under
// their own post). Public data for the same reason as CreatorStats: a
// finished report with no rules of its own.
class PostStats
{
public:
    PostStats();

    int views;            // recorded views (each person counts once per 30 minutes)
    int uniqueViewers;    // different people
    int likes;            // right now
    int comments;         // right now, replies included
    int shares;           // recorded shares
    int saves;            // right now
    float engagementRate; // (likes + comments + shares + saves) per 100 views
    int viewsBySource[AnalyticsRecord::SOURCE_COUNT];
};
