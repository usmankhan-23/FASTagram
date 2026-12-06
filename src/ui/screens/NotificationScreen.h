#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "core/NotificationNavigator.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/ScrollView.h"

// NotificationScreen (screen 09) is the fourth tab.
//   - N1: the signed-in account's notifications from the NotificationManager.
//     They form ONE family (Notification + its kinds); each one gives its own
//     text and icon, and ACTS ON ITS OWN CLICK through onClick(navigator).
//   - N2: unread rows are highlighted; "Mark all" marks everything as read
//     and "Clear" empties the list. The manager changes the list and the
//     unread count together.
//   - A notification about a post this viewer can no longer see (archived
//     with P9, or hidden by the visibility rule) stays in the list - an
//     archived post can be restored - but is marked "Post no longer
//     available", and clicking it shows a message instead of an empty
//     post screen.
//
// MULTIPLE INHERITANCE: the screen IS a Screen and IS the
// NotificationNavigator (an interface) that a clicked notification uses to
// say "open this post / profile / request list".
class NotificationScreen : public Screen, public NotificationNavigator
{
public:
    explicit NotificationScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

    // NotificationNavigator: what a notification may ask for when clicked.
    void openPost(int postId) override;
    void openProfile(int accountId) override;
    void openFollowRequests() override;
    void openChatWith(int accountId) override;
    void openMessageRequests() override;
    void openYourStories() override;
    void openStudyRooms() override;

private:
    static const int CLEAR_REQUEST = 1;

    void refresh();
    bool canOpenPost(int postId) const;   // the same rule as the post screen
    static Icons::Type iconFor(const std::string& iconName);

    // One entry per notification shown (copies for drawing; Id to act on).
    DynamicArray<int> notificationIds;
    DynamicArray<int> actorIds;
    DynamicArray<std::string> texts;
    DynamicArray<std::string> iconNames;
    DynamicArray<std::string> times;
    DynamicArray<bool> unread;
    DynamicArray<bool> postUnavailable;   // about a post this viewer cannot open now
    DynamicArray<Button> rows;

    // Motion: a row the screen has not shown before fades in (seconds since it
    // appeared; starts slightly below 0 for a small stagger). Rows that were
    // already on the list keep a large value, so they do not fade again.
    DynamicArray<float> rowAge;
    float rowFade(std::size_t row) const;   // 0 = hidden, 1 = fully shown

    // The colour of the small badge on the avatar, by kind of notification.
    static Color badgeColourFor(const std::string& iconName);

    ScrollView scroll;
    float headerY;
};
