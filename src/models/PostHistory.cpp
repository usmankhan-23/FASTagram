#include "models/PostHistory.h"

PostHistory::PostHistory()
    : postCount(0),
      likeCount(0)
{
}

void PostHistory::addPost(int dayNumber, int likes)
{
    postCount++;
    likeCount += likes;
    if (!postedOn(dayNumber))
    {
        postDays.push_back(dayNumber);
    }
}

int PostHistory::getPostCount() const
{
    return postCount;
}

int PostHistory::getLikeCount() const
{
    return likeCount;
}

bool PostHistory::postedOn(int dayNumber) const
{
    for (std::size_t i = 0; i < postDays.size(); i++)
    {
        if (postDays[i] == dayNumber)
        {
            return true;
        }
    }
    return false;
}

int PostHistory::getStreak(int todayDayNumber) const
{
    // Start today, or yesterday if nothing was posted today yet.
    int day = todayDayNumber;
    if (!postedOn(day))
    {
        day = todayDayNumber - 1;
    }

    int streak = 0;
    while (postedOn(day))
    {
        streak++;
        day--;
    }
    return streak;
}
