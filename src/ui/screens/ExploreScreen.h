#pragma once

#include "ui/screens/Screen.h"

// ExploreScreen is the second tab: a grid of public posts with search
// (features F2, Q1, Q2). Part 2B only provides the empty shell; the grid
// and search are added in part 2D.
class ExploreScreen : public Screen
{
public:
    explicit ExploreScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;
};
