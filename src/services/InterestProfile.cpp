#include "services/InterestProfile.h"

#include "core/TextParser.h"

InterestProfile::InterestProfile()
{
    for (int i = 0; i < EventInfo::CATEGORY_COUNT; i++)
    {
        eventCategoryWeights[i] = 0;
    }
    for (int i = 0; i < Listing::CATEGORY_COUNT; i++)
    {
        listingCategoryWeights[i] = 0;
    }
}

void InterestProfile::addTag(const std::string& tag, int weight)
{
    std::string key = TextParser::toLowercase(tag);
    if (key.empty() || weight <= 0)
    {
        return;
    }
    tagWeights[key] += weight;   // operator[] adds the key with 0 the first time
}

int InterestProfile::getTagWeight(const std::string& tag) const
{
    int place = tagWeights.indexOf(TextParser::toLowercase(tag));
    return place == -1 ? 0 : tagWeights.valueAt(static_cast<std::size_t>(place));
}

std::string InterestProfile::findStrongestTag(const DynamicArray<std::string>& tags) const
{
    std::string best = "";
    int bestWeight = 0;
    for (std::size_t i = 0; i < tags.size(); i++)
    {
        int weight = getTagWeight(tags[i]);
        if (weight > bestWeight)
        {
            bestWeight = weight;
            best = TextParser::toLowercase(tags[i]);
        }
    }
    return best;
}

void InterestProfile::addAuthor(int accountId, int weight)
{
    if (accountId <= 0 || weight <= 0)
    {
        return;
    }
    authorWeights[accountId] += weight;
}

int InterestProfile::getAuthorWeight(int accountId) const
{
    int place = authorWeights.indexOf(accountId);
    return place == -1 ? 0 : authorWeights.valueAt(static_cast<std::size_t>(place));
}

void InterestProfile::addEventCategory(int category, int weight)
{
    if (category >= 0 && category < EventInfo::CATEGORY_COUNT && weight > 0)
    {
        eventCategoryWeights[category] += weight;
    }
}

int InterestProfile::getEventCategoryWeight(int category) const
{
    if (category < 0 || category >= EventInfo::CATEGORY_COUNT)
    {
        return 0;
    }
    return eventCategoryWeights[category];
}

void InterestProfile::addListingCategory(int category, int weight)
{
    if (category >= 0 && category < Listing::CATEGORY_COUNT && weight > 0)
    {
        listingCategoryWeights[category] += weight;
    }
}

int InterestProfile::getListingCategoryWeight(int category) const
{
    if (category < 0 || category >= Listing::CATEGORY_COUNT)
    {
        return 0;
    }
    return listingCategoryWeights[category];
}

void InterestProfile::addWord(const std::string& word)
{
    std::string clean = TextParser::toLowercase(TextParser::trim(word));
    // Very short words ("a", "of") would match almost anything.
    if (clean.size() < 3)
    {
        return;
    }
    for (std::size_t i = 0; i < words.size(); i++)
    {
        if (words[i] == clean)
        {
            return;
        }
    }
    words.push_back(clean);
}

std::string InterestProfile::findWordIn(const std::string& text) const
{
    for (std::size_t i = 0; i < words.size(); i++)
    {
        if (TextParser::containsIgnoringCase(text, words[i]))
        {
            return words[i];
        }
    }
    return "";
}

bool InterestProfile::isEmpty() const
{
    if (!tagWeights.empty() || !authorWeights.empty() || !words.empty())
    {
        return false;
    }
    for (int i = 0; i < EventInfo::CATEGORY_COUNT; i++)
    {
        if (eventCategoryWeights[i] > 0)
        {
            return false;
        }
    }
    for (int i = 0; i < Listing::CATEGORY_COUNT; i++)
    {
        if (listingCategoryWeights[i] > 0)
        {
            return false;
        }
    }
    return true;
}
