#pragma once

#include <istream>
#include <ostream>
#include "core/DynamicArray.h"

#include "core/Serializable.h"

// Likeable is the COMMON BASE of everything that can be liked: posts (I1)
// and comments (I3). The handbook asks that posts and comments share the
// likeable behaviour ONCE instead of copying it into both classes.
//
// ENCAPSULATION (I1): the list of people who liked and the like count can
// never disagree, because there is no separate count at all - the count
// IS the size of the list, and the list only changes through toggleLike().
//
// It is still abstract (it does not implement write/read from Serializable);
// Post and Comment do, and call writeLikes()/readLikes() for their like list.
class Likeable : public Serializable
{
public:
    virtual ~Likeable();

    // Likes if not liked yet, otherwise unlikes. Returns true if the
    // account likes it NOW (after the call).
    bool toggleLike(int accountId);

    bool isLikedBy(int accountId) const;
    int getLikeCount() const;
    const DynamicArray<int>& getLikerIds() const;

    // Removes an account's like (used when that account is deleted).
    void removeLike(int accountId);

protected:
    Likeable();

    // Writes / reads the like list: the count, then each account Id.
    void writeLikes(std::ostream& out) const;
    void readLikes(std::istream& in);

private:
    DynamicArray<int> likerIds;
};
