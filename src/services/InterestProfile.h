#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "core/SortedMap.h"
#include "models/EventInfo.h"
#include "models/Listing.h"

// InterestProfile - what ONE person has shown interest in, worked out by
// the RecommendationEngine from what they really did:
//   - hashtags of posts they liked, saved, commented on, viewed or wrote;
//   - creators they engage with;
//   - categories of events they joined and of listings they asked about;
//   - words from the study rooms they are in (course codes, subjects).
//
// Each interest has a WEIGHT: a stronger action adds more (saving a post
// says more than scrolling past it). The engine compares new items with
// these weights to score them.
//
// It lives in the services layer next to the engine; it is a plain object
// made fresh for each request, so it never needs saving.
class InterestProfile
{
public:
    InterestProfile();

    void addTag(const std::string& tag, int weight);           // tag without '#', any case
    int getTagWeight(const std::string& tag) const;
    // The tag with the highest weight among "tags" ("" if none is known).
    std::string findStrongestTag(const DynamicArray<std::string>& tags) const;

    void addAuthor(int accountId, int weight);
    int getAuthorWeight(int accountId) const;

    void addEventCategory(int category, int weight);
    int getEventCategoryWeight(int category) const;

    void addListingCategory(int category, int weight);
    int getListingCategoryWeight(int category) const;

    void addWord(const std::string& word);                      // e.g. "cs1004", "calculus"
    // A known word found inside "text" ("" if none) - for listings and rooms.
    std::string findWordIn(const std::string& text) const;

    bool isEmpty() const;   // nothing known yet (a brand-new account)

private:
    SortedMap<std::string, int> tagWeights;
    SortedMap<int, int> authorWeights;
    int eventCategoryWeights[EventInfo::CATEGORY_COUNT];
    int listingCategoryWeights[Listing::CATEGORY_COUNT];
    DynamicArray<std::string> words;
};
