#pragma once

#include "core/DynamicArray.h"

// PostHistory is a small value object that sums up one account's posts for
// the streaks and badges of feature X8:
//   - how many posts, how many likes they received,
//   - on which calendar days the account posted.
//
// It is worked out fresh from the posts each time (by the PostManager),
// so it can never disagree with them and needs no storage of its own.
class PostHistory
{
public:
    PostHistory();

    void addPost(int dayNumber, int likes);

    int getPostCount() const;
    int getLikeCount() const;

    // Days in a row with at least one post, counting back from "today".
    // A streak is still alive if the last post was yesterday (you have
    // until the end of today to keep it going).
    int getStreak(int todayDayNumber) const;

private:
    bool postedOn(int dayNumber) const;

    int postCount;
    int likeCount;
    DynamicArray<int> postDays;   // each day only once
};
