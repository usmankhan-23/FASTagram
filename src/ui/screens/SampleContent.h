#pragma once

#include <string>

#include "ui/widgets/PostCard.h"

// TEMPORARY (Stage 2 only): sample posts and people for the UI skeleton.
//
// Stage 2 builds the screens before the model and service classes exist.
// Instead of copying the same sample posts into Home, Explore, Tag, Profile
// and Post details, they all read them from this one small class.
// In Stage 3 it is deleted and the screens ask the real managers
// (PostManager, UserManager, ...) instead.
//
// Everything is static: there is no SampleContent object.
class SampleContent
{
public:
    static const int POST_COUNT = 9;
    static const int PERSON_COUNT = 7;
    static const int TAG_COUNT = 6;

    // Fills a PostCard with sample post number "index" (0 to POST_COUNT - 1).
    static void loadPost(int index, PostCard& card);

    // The sample person who is "signed in" during Stage 2.
    static std::string getCurrentUserName();

    // Sample people: display name, @username and account type.
    static std::string getPersonName(int index);
    static std::string getPersonUsername(int index);
    static std::string getPersonType(int index);

    // True if the current user follows this person (for the Following feed).
    static bool isFollowed(const std::string& personName);

    // Popular hashtags shown as chips on Explore, e.g. "#fastlife".
    static std::string getTag(int index);
};
