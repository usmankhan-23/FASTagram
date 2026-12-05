#pragma once

#include <ostream>
#include <string>
#include "core/DynamicArray.h"

#include "core/Time.h"

// ProfileSummary is a small value object holding everything that goes into
// a profile export (feature D5): name, kind, counts, badges and a list of
// the account's posts.
//
// It is printed with the usual STREAM INSERTION operator, so a summary can
// be written to a file, to the console or into a string the same way:
//     std::cout << summary;      file << summary;
// operator<< is a NON-MEMBER FRIEND function: it is written outside the
// class but may read the private data.
class ProfileSummary
{
public:
    ProfileSummary(const std::string& displayName, const std::string& username,
                   const std::string& detailLine, const std::string& bio,
                   int followers, int following, int posts, int likesReceived,
                   int streakDays);

    void addBadge(const std::string& badgeName);
    void addPostLine(const std::string& line);

    friend std::ostream& operator<<(std::ostream& out, const ProfileSummary& summary);

private:
    std::string displayName;
    std::string username;
    std::string detailLine;
    std::string bio;
    int followerCount;
    int followingCount;
    int postCount;
    int likeCount;
    int streak;
    DynamicArray<std::string> badges;
    DynamicArray<std::string> postLines;
    Time createdAt;
};
