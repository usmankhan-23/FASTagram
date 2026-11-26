#pragma once

// NotificationObserver is an ABSTRACT INTERFACE for feature F6 (unread badge).
//
// The NotificationManager calls onNotificationsChanged() on every observer
// whenever its list or a read state changes (a notification was added, read,
// cleared or removed). An observer - the ScreenManager, which owns the
// bottom bar - then asks for the new unread count ONCE, instead of asking
// for it on every frame ("the bar hears about new notifications", F6).
//
// The NotificationManager does not own its observers.
class NotificationObserver
{
public:
    virtual ~NotificationObserver() = default;
    virtual void onNotificationsChanged() = 0;
};
