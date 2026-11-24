#pragma once

#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"

// FollowRequestsScreen - follow requests to a private account (feature R6).
// Each request moves from Pending to Accepted or Declined, and only in that
// order: once answered, its buttons disappear and its new state is shown.
// Accepting changes the follower counts straight away.
class FollowRequestsScreen : public Screen
{
public:
    explicit FollowRequestsScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    std::vector<Button> acceptButtons;
    std::vector<Button> declineButtons;
    std::vector<float> rowY;
    float rowX;
    float rowWidth;
};
