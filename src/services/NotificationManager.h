#pragma once

#include "core/DynamicArray.h"

#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "models/Notification.h"
#include "services/FileManager.h"
#include "services/NotificationObserver.h"
#include "services/UserManager.h"

// NotificationManager turns events into notifications (N1) and keeps their
// read state (N2). It is a LISTENER: the PostManager and UserManager only
// publish events ("account 3 liked post 12") and never include this class.
//
// N2: the list and the unread count always change together, because both
// come from this one class (the count is worked out from the list).
//
// Integration (handbook section 7): when a post is deleted its
// notifications go; when an account is deleted or blocked, notifications
// between those people go too.
//
// OWNERSHIP: every Notification* in "notifications" was created with "new"
// (by the NotificationFactory) and is deleted by this manager.
//
// F6: observers (NotificationObserver, not owned) are told about every
// change, so the unread badge never has to ask on every frame.
class NotificationManager : public InteractionListener
{
public:
    explicit NotificationManager(const UserManager& userManager);
    ~NotificationManager() override;

    NotificationManager(const NotificationManager&) = delete;
    NotificationManager& operator=(const NotificationManager&) = delete;

    bool loadNotifications(const FileManager& files);
    void saveNotifications(const FileManager& files);
    bool haveNotificationsChanged() const;

    // Newest first.
    DynamicArray<Notification*> getNotificationsFor(int recipientId) const;
    int countUnread(int recipientId) const;
    void markRead(int notificationId);
    void markAllRead(int recipientId);
    void clearAll(int recipientId);

    void onEvent(const InteractionEvent& event) override;

    // F6: the observer hears about every change of the list or a read state.
    void addObserver(NotificationObserver* observer);

private:
    void add(const InteractionEvent& event, int recipientId);
    bool isUnreadRepeat(const Notification& fresh) const;   // no repeated unread reactions/requests
    void removeWhere(int postId, int accountA, int accountB);
    void markChanged();   // to be saved (D1) + tell the observers (F6)

    const UserManager& users;
    DynamicArray<Notification*> notifications;
    bool notificationsChanged;
    DynamicArray<NotificationObserver*> observers;
};
