#pragma once

#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// SharePostScreen - "Send in a chat" for one post (feature I4).
//
// Lists the people you can write to - those you follow and those you
// already chat with (blocked people never appear) - with a search box.
// "Send" asks the ChatManager to put a SharedPostMessage into the chat
// with that person. Only the post's Id is sent (never a copy of the post),
// so the bubble always shows the post as it is now, or "Post unavailable"
// after it is deleted or hidden.
//
// The post must be visible to the SENDER when the screen opens and again
// when Send is pressed (it may have been deleted meanwhile).
class SharePostScreen : public Screen
{
public:
    SharePostScreen(ScreenManager& screenManager, int postId);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void collectPeople();
    bool canStillShare() const;   // the post exists and the sender may see it

    int postId;
    TextBox searchBox;
    ScrollView scroll;
    DynamicArray<int> peopleIds;          // everyone who may receive it
    DynamicArray<int> shownIds;           // after the search filter
    DynamicArray<Button> sendButtons;     // one per shown person
    DynamicArray<int> sentTo;             // sent during this visit
    DynamicArray<float> rowY;
    std::string lastFilter;
};
