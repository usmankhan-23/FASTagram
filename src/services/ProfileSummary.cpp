#include "services/ProfileSummary.h"

ProfileSummary::ProfileSummary(const std::string& name, const std::string& user,
                               const std::string& detail, const std::string& bioText,
                               int followers, int following, int posts, int likesReceived,
                               int streakDays)
    : displayName(name),
      username(user),
      detailLine(detail),
      bio(bioText),
      followerCount(followers),
      followingCount(following),
      postCount(posts),
      likeCount(likesReceived),
      streak(streakDays),
      createdAt(Time::now())
{
}

void ProfileSummary::addBadge(const std::string& badgeName)
{
    badges.push_back(badgeName);
}

void ProfileSummary::addPostLine(const std::string& line)
{
    postLines.push_back(line);
}

std::ostream& operator<<(std::ostream& out, const ProfileSummary& summary)
{
    out << "FASTagram profile summary\n";
    out << "=========================\n";
    out << "Name:       " << summary.displayName << " (@" << summary.username << ")\n";
    out << "Account:    " << summary.detailLine << "\n";
    if (!summary.bio.empty())
    {
        out << "Bio:        " << summary.bio << "\n";
    }
    out << "Followers:  " << summary.followerCount << "\n";
    out << "Following:  " << summary.followingCount << "\n";
    out << "Posts:      " << summary.postCount << "\n";
    out << "Likes:      " << summary.likeCount << " received\n";
    out << "Streak:     " << summary.streak << " day(s) in a row\n";

    out << "\nBadges:\n";
    if (summary.badges.empty())
    {
        out << "  (none yet)\n";
    }
    for (std::size_t i = 0; i < summary.badges.size(); i++)
    {
        out << "  - " << summary.badges[i] << "\n";
    }

    out << "\nPosts:\n";
    if (summary.postLines.empty())
    {
        out << "  (none yet)\n";
    }
    for (std::size_t i = 0; i < summary.postLines.size(); i++)
    {
        out << "  - " << summary.postLines[i] << "\n";
    }

    out << "\nExported on " << summary.createdAt.toDateTimeText() << "\n";
    return out;
}
