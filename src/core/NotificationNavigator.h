#pragma once

// NotificationNavigator is what a notification may DO when it is clicked
// (feature N1: "each member acts on its own click").
//
// A notification only knows Ids, so it cannot open screens itself (models
// never include ui headers). Instead its virtual onClick() calls one of these
// functions; the Notifications screen implements them by opening the right
// screen. ABSTRACT INTERFACE: only pure virtual functions.
class NotificationNavigator
{
public:
    virtual ~NotificationNavigator() = default;

    virtual void openPost(int postId) = 0;
    virtual void openProfile(int accountId) = 0;
    virtual void openFollowRequests() = 0;
    virtual void openChatWith(int accountId) = 0;   // M4, S4: the chat with that person
    virtual void openMessageRequests() = 0;         // M5
    virtual void openYourStories() = 0;             // S2: your active stories and their reactions
    virtual void openStudyRooms() {}                // campus: your study rooms (a default that does nothing)
};
