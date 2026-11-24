#pragma once

#include "ui/screens/Screen.h"

// NewPostScreen is the third tab: choose a kind of post, pick a picture,
// write a caption and publish (features C1-C4). Part 2B only provides the
// empty shell; the form is added in part 2D.
class NewPostScreen : public Screen
{
public:
    explicit NewPostScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;
};
