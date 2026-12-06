#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

// EventDetailScreen - one campus event: when and where, the category,
// places left, Going / Maybe / Can't go, Leave, Check in (attendance), who
// is going, and for the organiser Edit and Cancel. Every change goes
// through the EventManager, which checks the rules (capacity, cancelled,
// over, organiser only).
class EventDetailScreen : public Screen
{
public:
    EventDetailScreen(ScreenManager& screenManager, int eventPostId);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int CANCEL_REQUEST = 1;
    bool isOrganiser() const;
    void refreshPeople();
    void showResult(const std::string& success);

    int postId;
    ScrollView scroll;
    Avatar organiserAvatar;
    Button answerButtons[3];
    Button leaveButton;
    Button checkInButton;
    Button commentsButton;
    Button cancelButton;
    DynamicArray<int> peopleIds;
    DynamicArray<Avatar> peopleAvatars;

    float headerY;
    float detailsY;
    float detailsHeight;
    float peopleTitleY;
};
