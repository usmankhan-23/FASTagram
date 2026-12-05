#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// TagScreen - the tag page (feature Q2): every post with a given hashtag
// that the viewer may see. Opened by clicking a #tag in any caption or
// comment, or on Explore.
//
// The PostManager answers from its tag index (saved as tags.txt), which is
// built with the same TextParser that turns #tags into links (P6).
class TagScreen : public Screen
{
public:
    TagScreen(ScreenManager& screenManager, const std::string& hashtag);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();
    void layoutAll(Rectangle area);

    std::string tag;   // with the '#', e.g. "#fastlife"
    ScrollView scroll;
    DynamicArray<PostCard> cards;
    float headerY;
};
