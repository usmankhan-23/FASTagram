#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// StudyRoomScreen - one study room:
//   - the room facts (subject, course, members, open or invite only) and
//     Join / Leave; the owner can edit the room ("Edit");
//   - the focus timer: Start counts real time, Stop records the minutes for
//     you in this room (1 to 180); the leaderboard ranks members by minutes;
//   - study sessions: plan one (topic, date and time, length, place), mark
//     yourself as going, cancel your own (the owner may cancel any);
//   - "Group feed and members" opens the study group (X6) the room is built on.
// Rules live in the StudyRoomManager; this screen only shows its answers.
class StudyRoomScreen : public Screen
{
public:
    StudyRoomScreen(ScreenManager& screenManager, int groupId);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    bool isMember() const;
    bool isOwner() const;
    void refresh();
    void handleActions();
    void stopFocus();
    bool showProblem();   // shows an ErrorState message as a toast (true if there was one)

    int groupId;
    ScrollView scroll;
    Button joinButton;
    Button leaveButton;
    Button feedButton;

    // Focus timer (GetTime() seconds when started; < 0 = not running)
    double focusStartedAt;
    Button focusButton;

    // Sessions (entry i belongs together)
    DynamicArray<int> sessionIds;
    DynamicArray<Button> goingButtons;
    DynamicArray<Button> cancelButtons;
    Button planButton;
    bool planning;
    TextBox topicBox;
    TextBox whenBox;
    TextBox minutesBox;
    TextBox placeBox;
    Button scheduleButton;

    // Leaderboard (Ids and minutes, most first)
    DynamicArray<int> leaderIds;
    DynamicArray<int> leaderMinutes;

    float headerHeight;
    float focusY;
    float sessionsTitleY;
    float formY;
    float leaderTitleY;
};
