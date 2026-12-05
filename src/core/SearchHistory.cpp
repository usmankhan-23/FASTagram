#include "core/SearchHistory.h"

#include "core/TextParser.h"

void SearchHistory::remember(const std::string& query)
{
    // Remove spaces at both ends.
    std::size_t first = query.find_first_not_of(' ');
    if (first == std::string::npos)
    {
        return;   // empty or only spaces
    }
    std::size_t last = query.find_last_not_of(' ');
    std::string text = query.substr(first, last - first + 1);

    // The same search again (ignoring case): take the old copy out, so the
    // search moves to the top instead of appearing twice.
    std::string key = TextParser::toLowercase(text);
    for (std::size_t i = 0; i < entries.size(); i++)
    {
        if (TextParser::toLowercase(entries[i]) == key)
        {
            entries.erase(entries.begin() + i);
            break;
        }
    }

    entries.insert(entries.begin(), text);   // newest first

    // The history bounds itself: the oldest entry goes.
    if (static_cast<int>(entries.size()) > MAX_ENTRIES)
    {
        entries.pop_back();
    }
}

void SearchHistory::remove(int index)
{
    if (index >= 0 && index < static_cast<int>(entries.size()))
    {
        entries.erase(entries.begin() + index);
    }
}

void SearchHistory::clear()
{
    entries.clear();
}

const DynamicArray<std::string>& SearchHistory::getEntries() const
{
    return entries;
}

int SearchHistory::count() const
{
    return static_cast<int>(entries.size());
}
