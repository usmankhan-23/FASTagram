#include "services/BadgeManager.h"

#include "core/Time.h"
#include "models/FirstPostBadge.h"
#include "models/PopularBadge.h"
#include "models/StreakBadge.h"

BadgeManager::BadgeManager(const PostManager& postManager)
    : posts(postManager)
{
    badges.push_back(new FirstPostBadge());
    badges.push_back(new StreakBadge(3));
    badges.push_back(new StreakBadge(7));
    badges.push_back(new PopularBadge(10));
}

BadgeManager::~BadgeManager()
{
    for (std::size_t i = 0; i < badges.size(); i++)
    {
        delete badges[i];   // deleted through Badge* - the destructor is virtual
    }
}

const DynamicArray<Badge*>& BadgeManager::getAllBadges() const
{
    return badges;
}

DynamicArray<const Badge*> BadgeManager::getEarnedBadges(int accountId) const
{
    PostHistory history = posts.getHistory(accountId);
    int today = Time::now().getDayNumber();

    DynamicArray<const Badge*> earned;
    for (std::size_t i = 0; i < badges.size(); i++)
    {
        // Each badge decides for itself (virtual call).
        if (badges[i]->isEarned(history, today))
        {
            earned.push_back(badges[i]);
        }
    }
    return earned;
}

int BadgeManager::getStreak(int accountId) const
{
    return posts.getHistory(accountId).getStreak(Time::now().getDayNumber());
}
