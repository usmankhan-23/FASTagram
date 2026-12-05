#include "services/AppServices.h"

AppServices::AppServices(Session& sessionObject, EventHub& eventHub, UserManager& userManager,
                         PostManager& postManager, GroupManager& groupManager,
                         ChatManager& chatManager, StoryManager& storyManager,
                         NotificationManager& notificationManager,
                         SearchEngine& searchEngine, ImageStore& imageStore, TextStore& textStore,
                         const VisibilityRule& visibilityRule, const BadgeManager& badgeManager,
                         UsageClock& clock, BackupController& backupController)
    : session(sessionObject),
      events(eventHub),
      users(userManager),
      posts(postManager),
      groups(groupManager),
      chats(chatManager),
      stories(storyManager),
      notifications(notificationManager),
      search(searchEngine),
      images(imageStore),
      text(textStore),
      visibility(visibilityRule),
      badges(badgeManager),
      usageClock(clock),
      backups(backupController)
{
}

int AppServices::me() const
{
    return session.getCurrentAccountId();
}
