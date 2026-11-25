#include "services/MostLikedOrder.h"

bool MostLikedOrder::operator()(const Post* first, const Post* second) const
{
    if (first->getLikeCount() != second->getLikeCount())
    {
        return first->getLikeCount() > second->getLikeCount();
    }
    return *second < *first;
}

std::string MostLikedOrder::getName() const
{
    return "Most liked";
}
