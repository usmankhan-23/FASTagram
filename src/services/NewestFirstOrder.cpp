#include "services/NewestFirstOrder.h"

bool NewestFirstOrder::operator()(const Post* first, const Post* second) const
{
    // Post::operator< says "earlier than". The NEWER post comes first, so
    // "first before second" means second < first.
    return *second < *first;
}

std::string NewestFirstOrder::getName() const
{
    return "Newest";
}
