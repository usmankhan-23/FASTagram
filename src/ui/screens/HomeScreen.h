#pragma once

#include "ui/screens/Screen.h"

// HomeScreen is the first tab: the feed of posts from followed accounts
// (feature F1). Part 2B only provides the empty shell; the feed itself is
// added in part 2D.
class HomeScreen : public Screen
{
public:
    explicit HomeScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    bool showsLogo() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;
};
