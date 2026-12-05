#pragma once

#include <cstdint>
#include <istream>
#include <ostream>
#include <string>

#include "core/DynamicArray.h"

// ReactionSet holds the emoji reactions on ONE story or ONE chat message
// (features S2 and M4).
//
// RULE: at most one reaction per account. Choosing the same reaction again
// takes it back; choosing another one changes it. The set itself keeps this
// rule, so no screen or manager can create duplicates.
//
// COMPOSITION: a Story and a Message each HAVE one ReactionSet (a member
// object, not a pointer). It is a plain value: copying it copies the two
// lists (DynamicArray copies deeply), so no rule of three is needed here.
//
// It is not Serializable on its own; its owner writes it inside its own
// record with writeTo() / readFrom() (count, then each pair).
class ReactionSet
{
public:
    // The quick reactions. The numbers are stored in the files, so they must
    // never change; new kinds go at the end. NONE = no reaction.
    enum Kind : std::uint8_t
    {
        NONE = 0,
        LOVE = 1,    // red heart
        LAUGH = 2,   // tears of joy
        WOW = 3,     // surprised face
        SAD = 4,     // crying face
        FIRE = 5,    // fire
        CLAP = 6     // clapping hands
    };
    static const int KIND_COUNT = 6;          // LOVE .. CLAP
    static const int MAX_REACTIONS = 100000;  // a record with more is damaged

    // What react() did, so the caller can decide about a notification.
    enum Change { ADDED, CHANGED, REMOVED };

    // Sets (or takes back) the account's reaction. "kind" must be LOVE..CLAP.
    Change react(int accountId, Kind kind);

    // Takes away the account's reaction (no change if it had none).
    void remove(int accountId);

    void clear();

    Kind getReactionOf(int accountId) const;   // NONE if it has not reacted
    int countOf(Kind kind) const;
    int getTotal() const;
    bool isEmpty() const;
    int getAccountId(int index) const;         // index 0 .. getTotal()-1
    Kind getKind(int index) const;

    // The most used kinds first (ties: lower kind number first), only kinds
    // that were used. For the small summary under a message.
    DynamicArray<Kind> getKindsByCount() const;

    // Writes / reads: count, then (account Id, kind) pairs. readFrom()
    // reports a file error (ErrorState) for a bad count, a kind out of range
    // or the same account twice.
    void writeTo(std::ostream& out) const;
    void readFrom(std::istream& in, const std::string& fileName);

    static bool isValidKind(int kind);
    static std::string getName(Kind kind);   // "Love", "Haha", ... for tooltips and lists
    static Kind kindFromIndex(int index);    // 0 -> LOVE ... 5 -> CLAP

private:
    int findAccount(int accountId) const;   // index or -1

    DynamicArray<int> accountIds;   // parallel lists: entry i belongs together
    DynamicArray<std::uint8_t> kinds;
};
