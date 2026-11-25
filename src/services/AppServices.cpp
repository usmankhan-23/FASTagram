#include "services/AppServices.h"

AppServices::AppServices(Session& sessionObject, EventHub& eventHub, UserManager& userManager,
                         PostManager& postManager, GroupManager& groupManager,
                         ChatManager& chatManager, NotificationManager& notificationManager,
                         SearchEngine& searchEngine, ImageStore& imageStore, TextStore& textStore,
                         const VisibilityRule& visibilityRule, const BadgeManager& badgeManager)
    : session(sessionObject),
      events(eventHub),
      users(userManager),
      posts(postManager),
      groups(groupManager),
      chats(chatManager),
      notifications(notificationManager),
      search(searchEngine),
      images(imageStore),
      text(textStore),
      visibility(visibilityRule),
      badges(badgeManager)
{
}

int AppServices::me() const
{
    return session.getCurrentAccountId();
}
