#pragma once

#include <string>

#include "models/Post.h"

// FeedOrder is a FUNCTOR family for sorting the feed (feature F4).
//
// A functor is an object that can be "called" like a function, because it
// has an operator(). Here  order(a, b)  answers "should post a come before
// post b?". The feed holds whichever order it was given and simply calls it,
// so adding a new order never changes the feed itself.
//
// FeedOrder is the abstract base; the derived orders are:
//   NewestFirstOrder   - uses Post::operator< (F1)
//   MostLikedOrder     - most likes first
//   FollowingOnlyOrder - newest first, and only accounts the viewer follows
//                        (the feed asks keeps() before sorting)
class FeedOrder
{
public:
    virtual ~FeedOrder() = default;

    // True if "first" should be shown before "second".
    virtual bool operator()(const Post* first, const Post* second) const = 0;

    // Name shown on the sort chip.
    virtual std::string getName() const = 0;

    // Most orders keep every post; "following only" filters. The feed tells
    // it whether the viewer follows the author.
    virtual bool keeps(bool viewerFollowsAuthor, bool isOwnPost) const;
};
