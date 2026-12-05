#pragma once

#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"

// FollowRequestsScreen - follow requests to the signed-in private account
// (feature R6). A request moves from Pending to Accepted or Declined, and
// only in that order (the Relation object refuses anything else): once
// answered, its buttons disappear and its new state is shown. Accepting
// changes the follower counts, the requester's feed and the requester's
// notifications together (handbook section 7).
class FollowRequestsScreen : public Screen
{
public:
    explicit FollowRequestsScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    // The requests shown since the screen opened (answered ones stay listed
    // with their result). Entry i of each list belongs to request i.
    DynamicArray<int> requesterIds;
    DynamicArray<int> states;            // 0 pending, 1 accepted, 2 declined
    DynamicArray<Button> acceptButtons;
    DynamicArray<Button> declineButtons;
    DynamicArray<float> rowY;
    float rowX;
    float rowWidth;
};
