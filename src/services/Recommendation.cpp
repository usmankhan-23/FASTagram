#include "services/Recommendation.h"

Recommendation::Recommendation(Kind recommendationKind, int id, int strength, const std::string& why)
    : kind(recommendationKind),
      itemId(id),
      score(strength),
      reason(why)
{
}

Recommendation::Recommendation()
    : kind(POST),
      itemId(-1),
      score(0),
      reason("")
{
}

Recommendation::Kind Recommendation::getKind() const
{
    return kind;
}

int Recommendation::getItemId() const
{
    return itemId;
}

int Recommendation::getScore() const
{
    return score;
}

std::string Recommendation::getReason() const
{
    return reason;
}

bool Recommendation::operator<(const Recommendation& other) const
{
    if (score != other.score)
    {
        return score > other.score;
    }
    return itemId < other.itemId;
}

void Recommendation::keepBest(DynamicArray<Recommendation>& list, int maxCount)
{
    for (std::size_t i = 1; i < list.size(); i++)
    {
        std::size_t j = i;
        while (j > 0 && list[j] < list[j - 1])
        {
            Recommendation moved = list[j];
            list[j] = list[j - 1];
            list[j - 1] = moved;
            j--;
        }
    }
    while (static_cast<int>(list.size()) > maxCount)
    {
        list.erase(list.begin() + (list.size() - 1));
    }
}

std::string Recommendation::getKindName(int recommendationKind)
{
    switch (recommendationKind)
    {
    case POST:    return "Posts";
    case PERSON:  return "People";
    case EVENT:   return "Events";
    case LISTING: return "Marketplace";
    case ROOM:    return "Study rooms";
    default:      return "Other";
    }
}
