#pragma once

#include "core/EventHub.h"
#include "core/Session.h"
#include "core/UsageClock.h"
#include "services/BackupController.h"
#include "services/BadgeManager.h"
#include "services/ChatManager.h"
#include "services/GroupManager.h"
#include "services/ImageStore.h"
#include "services/NotificationManager.h"
#include "services/PostManager.h"
#include "services/SavedManager.h"
#include "services/EventManager.h"
#include "services/MarketplaceManager.h"
#include "services/StudyRoomManager.h"
#include "services/LostFoundManager.h"
#include "services/ModerationManager.h"
#include "services/AnalyticsManager.h"
#include "services/RecommendationEngine.h"
#include "services/SearchEngine.h"
#include "services/StoryManager.h"
#include "services/TextStore.h"
#include "services/UserManager.h"
#include "services/VisibilityRule.h"

// AppServices is a small "bundle of references" to the one Session and the
// managers. The Application owns all of them; it builds one AppServices
// and gives it to the ScreenManager, which passes it on to every screen.
//
// Why references? The screens USE the managers but do not own them, and a
// reference can never be null - every screen is guaranteed to have them.
// Passing one bundle instead of ten separate parameters keeps every screen
// constructor short. This is not a global: only code that is handed the
// bundle can reach the managers.
//
// The members are public on purpose: this class holds no data of its own
// and has no rules to protect.
class AppServices
{
public:
    AppServices(Session& session, EventHub& events, UserManager& users, PostManager& posts,
                GroupManager& groups, ChatManager& chats, StoryManager& stories,
                NotificationManager& notifications,
                SearchEngine& search, ImageStore& images, TextStore& text,
                const VisibilityRule& visibility, const BadgeManager& badges,
                UsageClock& usageClock, BackupController& backups, SavedManager& saved,
                EventManager& campusEvents, MarketplaceManager& market, StudyRoomManager& rooms,
                LostFoundManager& lostFound, ModerationManager& moderation, AnalyticsManager& analytics,
                const RecommendationEngine& recommendations);

    Session& session;
    EventHub& events;
    UserManager& users;
    PostManager& posts;
    GroupManager& groups;
    ChatManager& chats;
    StoryManager& stories;      // S1-S4 stories and R5 highlights
    NotificationManager& notifications;
    SearchEngine& search;
    ImageStore& images;
    TextStore& text;
    const VisibilityRule& visibility;
    const BadgeManager& badges;
    UsageClock& usageClock;     // T5: the Settings screen changes the reminder time
    BackupController& backups;  // D4: backup and restore (the Application)
    SavedManager& saved;        // P8: saved posts and collections
    EventManager& campusEvents; // campus events (categories, capacity, check-in)
    MarketplaceManager& market; // campus marketplace
    StudyRoomManager& rooms;    // study rooms and sessions
    LostFoundManager& lostFound;// lost and found 2.0 (claims, matching)
    ModerationManager& moderation; // anonymous posts, reports, admin review
    AnalyticsManager& analytics;   // creator analytics (views are recorded by the screens)
    const RecommendationEngine& recommendations; // "For you" suggestions

    // The signed-in account's Id (a shortcut for session.getCurrentAccountId()).
    int me() const;
};
