#pragma once

#include <string>

#include "core/DynamicArray.h"

// Recommendation - ONE suggestion made by the RecommendationEngine: what it
// is (a post, a person, an event, a listing or a study room), its Id, how
// strongly it is recommended, and the REASON shown to the person ("Because
// you like #ai", "Followed by Sara and 2 others you follow").
//
// Every recommendation carries a reason on purpose: people can see why
// something was picked, and nothing is suggested without a real signal.
//
// It holds Ids only - the screen looks the item up when it draws it, so a
// suggestion for something deleted in the meantime is simply skipped.
class Recommendation
{
public:
    enum Kind { POST = 0, PERSON = 1, EVENT = 2, LISTING = 3, ROOM = 4 };
    static const int KIND_COUNT = 5;

    Recommendation(Kind kind, int itemId, int score, const std::string& reason);
    Recommendation();   // an empty one (DynamicArray needs a default constructor)

    Kind getKind() const;
    int getItemId() const;
    int getScore() const;
    std::string getReason() const;

    // "Comes before": a higher score first; on a tie the smaller Id, so the
    // order never changes between two runs with the same data.
    bool operator<(const Recommendation& other) const;

    // Keeps the best "maxCount" of the list, best first (insertion sort
    // with operator<).
    static void keepBest(DynamicArray<Recommendation>& list, int maxCount);

    static std::string getKindName(int kind);   // "Posts", "People", ...

private:
    Kind kind;
    int itemId;
    int score;
    std::string reason;
};
