#include "services/NotificationManager.h"

#include <fstream>

#include "core/FileException.h"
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
    if (!files.fileExists("notifications.dat"))
    {
        return false;
    }
    std::ifstream in(files.getFilePath("notifications.dat"), std::ios::binary);
    if (!in)
    {
        throw FileException("Could not open notifications.dat.");
    }
    int count = files.readHeader(in);
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        Notification* notification = NotificationFactory::createEmpty(tag);
        try
        {
            files.readRecordInto(bytes, *notification, "notifications.dat");
        }
        catch (const FileException&)
        {
            delete notification;
            throw;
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
        throw FileException("Could not write notifications.dat.");
    }
    files.replaceWithTempFile("notifications.dat");
    notificationsChanged = false;
}

bool NotificationManager::haveNotificationsChanged() const
{
    return notificationsChanged;
}

std::vector<Notification*> NotificationManager::getNotificationsFor(int recipientId) const
{
    std::vector<Notification*> list;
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
    std::vector<Notification*> list = getNotificationsFor(recipientId);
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
    if (notification != nullptr)
    {
        notifications.push_back(notification);
        markChanged();
    }
}

void NotificationManager::onEvent(const InteractionEvent& event)
{
    switch (event.getKind())
    {
    case InteractionEvent::NOTICE_PUBLISHED:
    {
        // X2: one notification for every account.
        const std::vector<Account*>& accounts = users.getAccounts();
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
