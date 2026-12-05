#pragma once

#include <string>
#include "core/DynamicArray.h"

// SearchHistory - feature Q3 (recent searches).
//
// A short list of what one person searched for, newest first. It BOUNDS
// ITSELF: it never holds more than MAX_ENTRIES searches - remembering one
// more drops the oldest (handbook: "the history refuses to grow without
// limit"). Searching for the same text again (upper or lower case does not
// matter) moves it back to the top instead of adding a copy.
//
// Entries can be removed one at a time or all together.
// The history lives only in memory, for the current run of the program.
class SearchHistory
{
public:
    static const int MAX_ENTRIES = 8;

    // Remembers a search. Spaces at the start and end are removed; an empty
    // search is ignored.
    void remember(const std::string& query);

    // Removes the entry at "index" (0 = newest). A wrong index is ignored.
    void remove(int index);
    void clear();

    const DynamicArray<std::string>& getEntries() const;   // newest first
    int count() const;

private:
    DynamicArray<std::string> entries;
};
