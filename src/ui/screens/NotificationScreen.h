#pragma once

#include <string>
#include <vector>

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

private:
    static const int CLEAR_REQUEST = 1;

    void refresh();
    static Icons::Type iconFor(const std::string& iconName);

    // One entry per notification shown (copies for drawing; Id to act on).
    std::vector<int> notificationIds;
    std::vector<int> actorIds;
    std::vector<std::string> texts;
    std::vector<std::string> iconNames;
    std::vector<std::string> times;
    std::vector<bool> unread;
    std::vector<Button> rows;

    ScrollView scroll;
    float headerY;
};
