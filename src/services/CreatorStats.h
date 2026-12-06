#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "models/AnalyticsRecord.h"

// CreatorStats - a SNAPSHOT of one creator's numbers for one period (the
// last 7 or 28 days), made by AnalyticsManager::getCreatorStats() and only
// read by the Insights screen.
//
// Why public data members? This class is a finished report: it has no
// rules to protect and nothing changes it after it is made (like a row of
// numbers on paper). Getters for thirty numbers would only add noise. The
// manager that fills it in is where the rules are.
class CreatorStats
{
public:
    CreatorStats();

    // Percentage change from "before" to "now", e.g. 10 -> 15 gives 50.
    // 0 -> something gives 100; 0 -> 0 gives 0.
    static int changePercent(int before, int now);

    int periodDays;

    // --- This period (from the recorded activity) ---
    int views;
    int uniqueViewers;
    int profileVisits;
    int likes;
    int comments;
    int shares;
    int saves;
    int engagements;          // likes + comments + shares + saves
    int newFollowers;
    int lostFollowers;
    float engagementRate;     // engagements per 100 views (0 when there were no views)

    // --- The period before, the same length (for "+12%") ---
    int previousViews;
    int previousEngagements;
    int previousProfileVisits;

    // --- Right now (from the managers, not only this period) ---
    int followerCount;
    int postCount;
    int totalLikes;           // on every post, ever
    int totalComments;
    int totalSaves;

    // --- Per day, oldest first (periodDays entries each) ---
    DynamicArray<int> dailyViews;
    DynamicArray<int> dailyEngagements;
    DynamicArray<std::string> dayLabels;   // "6" = the day of the month

    // --- Audience (counts only; no names are ever kept here) ---
    DynamicArray<std::string> audienceTypes;   // "Student", "Faculty", ...
    DynamicArray<int> audienceCounts;          // unique viewers of each type
    int viewsFromFollowers;
    int viewsFromOthers;
    int viewsBySource[AnalyticsRecord::SOURCE_COUNT];
    int busiestHour;          // 0-23 with the most activity, -1 = no activity

    // --- Best posts this period (most views + engagements first) ---
    DynamicArray<int> topPostIds;
    DynamicArray<int> topPostViews;
    DynamicArray<int> topPostEngagements;
};
