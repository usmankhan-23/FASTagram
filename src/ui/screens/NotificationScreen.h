#pragma once

#include "ui/screens/Screen.h"

// NotificationScreen is the fourth tab: likes, comments, follows and
// notices (features N1, N2). Part 2B only provides the empty shell; the
// list is added in part 2E.
class NotificationScreen : public Screen
{
public:
    explicit NotificationScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;
};
