#include "services/AppServices.h"

AppServices::AppServices(Session& sessionObject, EventHub& eventHub, UserManager& userManager,
                         PostManager& postManager, GroupManager& groupManager,
                         ChatManager& chatManager, StoryManager& storyManager,
                         NotificationManager& notificationManager,
                         SearchEngine& searchEngine, ImageStore& imageStore, TextStore& textStore,
                         const VisibilityRule& visibilityRule, const BadgeManager& badgeManager,
                         UsageClock& clock, BackupController& backupController,
                         SavedManager& savedManager, EventManager& eventManager,
                         MarketplaceManager& marketplaceManager, StudyRoomManager& studyRoomManager,
                         LostFoundManager& lostFoundManager, ModerationManager& moderationManager,
                         AnalyticsManager& analyticsManager, const RecommendationEngine& recommendationEngine)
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
      backups(backupController),
      saved(savedManager),
      campusEvents(eventManager),
      market(marketplaceManager),
      rooms(studyRoomManager),
      lostFound(lostFoundManager),
      moderation(moderationManager),
      analytics(analyticsManager),
      recommendations(recommendationEngine)
{
}

int AppServices::me() const
{
    return session.getCurrentAccountId();
}
