#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// StudyGroupScreen - private study groups with their own feed (feature X6),
// opened from the Profile tab or the campus board.
//   - "My groups" chips switch between the groups you belong to; "New group"
//     creates one with you as the owner.
//   - Owner, moderator and member roles. PERMISSIONS TRAVEL WITH THE ROLE:
//     the screen asks the GroupRole (canPost, canRemoveMembers,
//     canChangeRoles, canDeleteAnyPost) and never checks who the user is.
//     Owners and moderators add and remove members; the owner changes roles.
//   - The group feed: text posts that only members can see (the
//     VisibilityRule checks membership) and write.
// Groups are stored in groups.dat; group posts in posts.dat with their group Id.
class StudyGroupScreen : public Screen
{
public:
    // groupId = -1 opens your first group.
    StudyGroupScreen(ScreenManager& screenManager, int groupId);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();
    void layoutAll(Rectangle area);

    int groupId;                     // -1 = you have no groups yet
    ScrollView scroll;

    // My groups
    DynamicArray<int> myGroupIds;
    DynamicArray<Button> groupChips;
    Button newGroupButton;
    bool creating;
    TextBox newGroupBox;
    Button createButton;

    // Members of the current group (entry i belongs together)
    DynamicArray<int> memberIds;
    DynamicArray<Button> roleButtons;    // owner: switch Member <-> Moderator
    DynamicArray<Button> removeMemberButtons;
    TextBox addMemberBox;
    Button addMemberButton;
    Button leaveButton;

    // Feed of the current group
    TextBox postBox;
    Button postButton;
    DynamicArray<int> postIds;
    DynamicArray<Button> removePostButtons;
    DynamicArray<float> postY;

    // Layout results
    float headerY;
    float membersTitleY;
    float feedTitleY;
};
