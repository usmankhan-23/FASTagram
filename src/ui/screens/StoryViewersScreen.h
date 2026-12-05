#pragma once

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

// StoryViewersScreen - who saw one of YOUR stories, and how they reacted
// (feature S4). The StoryManager only gives the list to the story's owner
// (an empty list for anyone else), so opening it for someone else's story
// shows nothing. Deleted and blocked accounts are left out. Clicking a row
// opens that person's profile.
class StoryViewersScreen : public Screen
{
public:
    StoryViewersScreen(ScreenManager& screenManager, int storyId);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    int storyId;
    ScrollView scroll;
    DynamicArray<int> viewerIds;
    DynamicArray<Button> rows;
    bool available;
};
