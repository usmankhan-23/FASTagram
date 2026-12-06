#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "core/Time.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ReactionPicker.h"
#include "ui/widgets/TextBox.h"
#include "ui/widgets/VideoPlayer.h"

// StoryViewerScreen - the full-screen story viewer (features S2, S4, R5).
//
// Two ways to open it:
//   - with a list of people (the Home story row): it shows each person's
//     active stories, oldest first, then moves on to the next person;
//   - with a highlight Id (a profile's highlights row): it shows the
//     highlight's saved snapshots.
//
// - Progress bars at the top, one per story; each story stays 5 seconds
//   (paused while you hold the mouse on it or type a reply).
// - Click the left third / Left arrow: back. Click elsewhere / Right arrow:
//   forward. Esc or the X closes it.
// - The screen keeps only Ids and copies of names, never Story pointers:
//   every frame it asks the StoryManager again, so a story that expires or
//   is deleted while it is open is simply skipped (no dangling pointer).
// - Someone else's story: a reaction row (one reaction per person, the same
//   again takes it back) and a reply box (the reply goes into the normal
//   chat, S4). Your own story: "Seen by N" (viewer list), add to a
//   highlight, delete.
// - B1 video stories: the video plays (no controls - taps still mean back /
//   forward, holding pauses it) and the story lasts as long as the video;
//   its progress bar follows the video.
class StoryViewerScreen : public Screen
{
public:
    static constexpr float STORY_SECONDS = 5.0f;

    StoryViewerScreen(ScreenManager& screenManager, const DynamicArray<int>& ownerIds, std::size_t startOwner);
    StoryViewerScreen(ScreenManager& screenManager, int highlightId);

    std::string getTitle() const override;
    bool showsTopBar() const override;   // full screen
    void onConfirmResult(int requestId, bool confirmed) override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    // Fills the current items from the StoryManager; false = nothing left.
    bool loadCurrent();
    void goNext();
    void goPrevious();
    void close();
    Rectangle pictureRect(Rectangle area) const;
    float bottomBarHeight() const;
    bool isOwnStory() const;
    void updateViewerControls(Rectangle area);
    void updateOwnerControls(Rectangle area);
    void drawHeader(Rectangle area) const;

    bool highlightMode;
    int highlightId;
    DynamicArray<int> owners;
    std::size_t ownerIndex;
    int storyIndex;              // -1 = "the last one" (after going back)
    int currentStoryId;          // keeps our place when the list changes
    int lastViewedId;
    float elapsed;               // seconds on the current story
    float holdSeconds;           // how long the mouse is held on the picture
    bool holding;
    bool closed;

    // The current owner's items (copied every frame).
    int ownerId;
    std::string title;           // highlight title, or ""
    DynamicArray<int> itemStoryIds;
    DynamicArray<std::string> itemImages;
    DynamicArray<Time> itemTimes;
    DynamicArray<std::string> itemVideos;   // B1: the video's name, "" for a picture story
    DynamicArray<float> itemSeconds;        // how long each story shows

    // B1: ONE player, loaded with the current story's video (if it has one).
    void syncPlayer(Rectangle picture);
    float currentStorySeconds() const;
    VideoPlayer player;
    int playerStoryId;                      // the story loaded in the player (-1 = none)

    Button closeButton;
    ReactionPicker reactionPicker;
    TextBox replyBox;
    Button sendButton;
    Button viewersButton;
    Button highlightButton;
    Button deleteButton;
    Button editHighlightButton;
};
