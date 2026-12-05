#include "services/NotificationManager.h"

#include <fstream>

#include "core/ErrorState.h"
#include "services/NotificationFactory.h"

NotificationManager::NotificationManager(const UserManager& userManager)
    : users(userManager),
      notificationsChanged(false)
{
}

NotificationManager::~NotificationManager()
{
    for (std::size_t i = 0; i < notifications.size(); i++)
    {
        delete notifications[i];
    }
}

bool NotificationManager::loadNotifications(const FileManager& files)
{
    bool fileFound = files.fileExists("notifications.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("notifications.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open notifications.dat.");
        return false;
    }
    int count = files.readHeader(in);
    if (ErrorState::hasError())
    {
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (ErrorState::hasError())
        {
            return false;
        }
        Notification* notification = NotificationFactory::createEmpty(tag);
        if (notification == nullptr)
        {
            return false;   // unknown tag: the factory reported it
        }
        files.readRecordInto(bytes, *notification, "notifications.dat");
        if (ErrorState::hasError())
        {
            delete notification;   // do not leak the half-read object
            return false;
        }
        notifications.push_back(notification);
    }
    // F6: the badge shows the loaded state (nothing needs saving yet).
    for (std::size_t i = 0; i < observers.size(); i++)
    {
        observers[i]->onNotificationsChanged();
    }
    return true;
}

void NotificationManager::saveNotifications(const FileManager& files)
{
    std::ofstream out(files.getTempFilePath("notifications.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(notifications.size()));
    for (std::size_t i = 0; i < notifications.size(); i++)
    {
        files.writeRecord(out, notifications[i]->getTypeTag(), *notifications[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write notifications.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a record could not be written: keep the old file
    }
    files.replaceWithTempFile("notifications.dat");
    if (ErrorState::hasError())
    {
        return;
    }
    notificationsChanged = false;
}

bool NotificationManager::haveNotificationsChanged() const
{
    return notificationsChanged;
}

DynamicArray<Notification*> NotificationManager::getNotificationsFor(int recipientId) const
{
    DynamicArray<Notification*> list;
    // Walk backwards: newer notifications were added later.
    for (int i = static_cast<int>(notifications.size()) - 1; i >= 0; i--)
    {
        Notification* notification = notifications[i];
        if (notification->getRecipientId() == recipientId &&
            !users.isBlockedEitherWay(recipientId, notification->getActorId()))
        {
            list.push_back(notification);
        }
    }
    return list;
}

int NotificationManager::countUnread(int recipientId) const
{
    DynamicArray<Notification*> list = getNotificationsFor(recipientId);
    int count = 0;
    for (std::size_t i = 0; i < list.size(); i++)
    {
        if (!list[i]->isRead())
        {
            count++;
        }
    }
    return count;
}

void NotificationManager::markRead(int notificationId)
{
    for (std::size_t i = 0; i < notifications.size(); i++)
    {
        if (notifications[i]->getId() == notificationId && !notifications[i]->isRead())
        {
            notifications[i]->markRead();
            markChanged();
        }
    }
}

void NotificationManager::markAllRead(int recipientId)
{
    for (std::size_t i = 0; i < notifications.size(); i++)
    {
        if (notifications[i]->getRecipientId() == recipientId && !notifications[i]->isRead())
        {
            notifications[i]->markRead();
            markChanged();
        }
    }
}

void NotificationManager::clearAll(int recipientId)
{
    for (std::size_t i = 0; i < notifications.size();)
    {
        if (notifications[i]->getRecipientId() == recipientId)
        {
            delete notifications[i];
            notifications.erase(notifications.begin() + i);
            markChanged();
        }
        else
        {
            i++;
        }
    }
}

// ---------------------------------------------------------------------------
// Listener
// ---------------------------------------------------------------------------

void NotificationManager::add(const InteractionEvent& event, int recipientId)
{
    // Nobody is notified about their own actions, about deleted accounts,
    // or by someone they blocked (or who blocked them).
    if (recipientId == event.getActorId() || users.findAccount(recipientId) == nullptr ||
        users.isBlockedEitherWay(recipientId, event.getActorId()))
    {
        return;
    }
    Notification* notification = NotificationFactory::createForEvent(event, recipientId);
    if (notification != nullptr && isUnreadRepeat(*notification))
    {
        delete notification;   // no spam: the same unread one is already there
        return;
    }
    if (notification != nullptr)
    {
        notifications.push_back(notification);
        markChanged();
    }
}

// Story and message reactions, story replies and message requests can come
// many times in a row from the same person (changing a reaction, writing
// several replies). While the person has not read the first one, a second
// of the same kind from the same actor adds nothing - so it is not added.
bool NotificationManager::isUnreadRepeat(const Notification& fresh) const
{
    std::uint8_t tag = fresh.getTypeTag();
    if (tag != Notification::TAG_STORY_REACTION && tag != Notification::TAG_STORY_REPLY &&
        tag != Notification::TAG_MESSAGE_REACTION && tag != Notification::TAG_MESSAGE_REQUEST)
    {
        return false;   // the older kinds keep their behaviour
    }
    for (std::size_t i = 0; i < notifications.size(); i++)
    {
        const Notification* n = notifications[i];
        if (!n->isRead() && n->getTypeTag() == tag && n->getRecipientId() == fresh.getRecipientId() &&
            n->getActorId() == fresh.getActorId())
        {
            return true;
        }
    }
    return false;
}

void NotificationManager::onEvent(const InteractionEvent& event)
{
    switch (event.getKind())
    {
    case InteractionEvent::NOTICE_PUBLISHED:
    {
        // X2: one notification for every account.
        const DynamicArray<Account*>& accounts = users.getAccounts();
        for (std::size_t i = 0; i < accounts.size(); i++)
        {
            add(event, accounts[i]->getId());
        }
        break;
    }
    case InteractionEvent::POST_DELETED:
        removeWhere(event.getPostId(), -1, -1);
        break;
    case InteractionEvent::ACCOUNT_DELETED:
        removeWhere(-1, event.getActorId(), -1);
        break;
    case InteractionEvent::BLOCKED:
        removeWhere(-1, event.getActorId(), event.getTargetAccountId());
        break;
    case InteractionEvent::MESSAGE_REQUEST_DECLINED:
        // M5: the declined request's notification goes with the chat.
        for (std::size_t i = 0; i < notifications.size();)
        {
            Notification* n = notifications[i];
            if (n->getTypeTag() == Notification::TAG_MESSAGE_REQUEST && n->getRecipientId() == event.getActorId() &&
                n->getActorId() == event.getTargetAccountId())
            {
                delete n;
                notifications.erase(notifications.begin() + i);
                markChanged();
            }
            else
            {
                i++;
            }
        }
        break;
    default:
        // Likes, comments, follows, ... go to the target account. The
        // factory returns nullptr for events that make no notification.
        add(event, event.getTargetAccountId());
        break;
    }
}

void NotificationManager::addObserver(NotificationObserver* observer)
{
    if (observer != nullptr)
    {
        observers.push_back(observer);
    }
}

void NotificationManager::markChanged()
{
    notificationsChanged = true;
    for (std::size_t i = 0; i < observers.size(); i++)
    {
        observers[i]->onNotificationsChanged();
    }
}

// Removes notifications about a post (postId != -1), involving one account
// (accountA, accountB == -1), or between two accounts (both given).
void NotificationManager::removeWhere(int postId, int accountA, int accountB)
{
    for (std::size_t i = 0; i < notifications.size();)
    {
        Notification* n = notifications[i];
        bool remove = false;
        if (postId != -1)
        {
            remove = n->getPostId() == postId;
        }
        else if (accountB == -1)
        {
            remove = n->getRecipientId() == accountA || n->getActorId() == accountA;
        }
        else
        {
            remove = (n->getRecipientId() == accountA && n->getActorId() == accountB) ||
                     (n->getRecipientId() == accountB && n->getActorId() == accountA);
        }

        if (remove)
        {
            delete n;
            notifications.erase(notifications.begin() + i);
            markChanged();
        }
        else
        {
            i++;
        }
    }
}
