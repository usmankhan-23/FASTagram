#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/ScrollView.h"

// NotificationScreen (screen 09) is the fourth tab.
//   - N1: likes, comments, follows, accepted requests, notices and messages,
//     each kind with its own icon and its own click action (open the post,
//     the profile or the chat).
//   - N2: unread dots; "Mark all" marks everything as read and "Clear"
//     empties the list. The list and the unread count change together.
//
// Stage 2 keeps sample notifications in this screen. In Stage 3 they are a
// family of Notification classes (each acting on its own click) owned by
// the NotificationManager, which hears about events from other modules.
class NotificationScreen : public Screen
{
public:
    explicit NotificationScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    enum Kind { LIKE, COMMENT, FOLLOW, REQUEST_ACCEPTED, NOTICE, MESSAGE };
    static const int CLEAR_REQUEST = 1;

    void add(Kind kind, int person, const std::string& text, const std::string& time, int post, bool unread);
    int countUnread() const;
    void openNotification(int index);
    static Icons::Type iconFor(Kind kind);

    // One entry per notification (parallel lists).
    std::vector<Kind> kinds;
    std::vector<int> people;
    std::vector<std::string> texts;
    std::vector<std::string> times;
    std::vector<int> posts;          // sample post it is about, or -1
    std::vector<bool> unread;
    std::vector<Button> rows;

    ScrollView scroll;
    float headerY;
};
