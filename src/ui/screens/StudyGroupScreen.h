#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// StudyGroupScreen - a private study group with its own feed (feature X6),
// opened from the Profile tab ("Groups") or from the campus board.
//   - Owner, moderator and member roles. Permissions travel with the role:
//     owners and moderators may remove any post, members only their own,
//     and only members can see the feed and post in it.
//   - "My groups" chips switch between the groups.
//
// Stage 2 keeps the sample groups in this screen. In Stage 3 they are Group
// objects (stored in groups.dat) that hold member IDs and roles.
class StudyGroupScreen : public Screen
{
public:
    StudyGroupScreen(ScreenManager& screenManager, int firstGroup);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int GROUP_COUNT = 2;

    void addMember(int group, int person, const std::string& role);
    void addPost(int group, int author, const std::string& text, const std::string& time);
    std::string getMyRole() const;
    bool canRemove(int post) const;
    int countMembers() const;

    int group;
    ScrollView scroll;
    Button groupChips[GROUP_COUNT];
    TextBox postBox;
    Button postButton;

    // Members (parallel lists)
    std::vector<int> memberGroups;
    std::vector<int> memberPeople;
    std::vector<std::string> memberRoles;

    // Group posts (parallel lists)
    std::vector<int> postGroups;
    std::vector<int> postAuthors;
    std::vector<std::string> postTexts;
    std::vector<std::string> postTimes;
    std::vector<Button> removeButtons;

    // Layout results
    float headerY;
    float membersTitleY;
    float feedTitleY;
    std::vector<int> shownPosts;
    std::vector<float> postY;
};
