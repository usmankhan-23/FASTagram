#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "raylib.h"
#include "core/AppConfig.h"
#include "core/EventHub.h"
#include "core/Session.h"
#include "core/UsageClock.h"
#include "services/ActivityLog.h"
#include "services/AppServices.h"
#include "services/BackupController.h"
#include "services/BadgeManager.h"
#include "services/ChatManager.h"
#include "services/FileManager.h"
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
#include "ui/screens/ScreenManager.h"

// Application is the top of the program (the App layer).
// Its job, as described in the handbook:
//   - create the managers and the first screen,
//   - open the window, load the data files and run the main loop,
//   - save changed data during the run and everything once more on exit.
// main.cpp only creates an Application and calls run().
//
// OOP concept - COMPOSITION: the Application "has" every manager as a
// normal member object. They are created together with the Application (in
// the order they are listed below, so each one exists before the ones that
// use it) and destroyed automatically, in reverse order, when it ends.
//
// The listener arrangement (handbook section 7) is set up here: the managers
// that react to events are registered on the one EventHub.
//
// D4: the Application is the BackupController, because only it can save ALL
// data before a backup and try loading a backup with fresh managers before
// a restore. The copying itself is done by the FileManager.
class Application : public BackupController
{
public:
    Application();

    // --- D4: BackupController (used by the Settings and Restore screens) ---
    std::string makeBackup() override;
    DynamicArray<std::string> listBackups() const override;
    void scheduleRestore(const std::string& backupName) override;
    std::string getScheduledRestore() const override;
    void cancelScheduledRestore() override;

    // Opens the window, runs the main loop and closes everything at the end.
    void run();

private:
    // Window sizes required by the handbook (section 3.2).
    static const int DEFAULT_WINDOW_WIDTH = 480;
    static const int DEFAULT_WINDOW_HEIGHT = 820;
    static const int MIN_WINDOW_WIDTH = 360;
    static const int MIN_WINDOW_HEIGHT = 640;
    static const int COLUMN_WIDTH = 480;   // wide windows keep a centred 480 px column

    void startUp();
    void loadAllData();          // D1/D2/D3: config first, then every data file
    void loadDataFiles(std::string& fileName);   // the .dat files; fileName = the one being read
    void saveChangedData();      // D1: only the files whose records changed
    void saveAllData();          // on exit: everything
    void updateConfig();         // copies the theme and the next Ids into the config
    void drawFrame() const;      // const: drawing only reads the Application
    void shutDown();
    void applyScheduledRestore();                                // D4: at startup, before loading
    void checkBackupLoads(const std::string& backupName) const;  // D4: trial load, reports an error if bad

    // The centred app column for the current window size.
    Rectangle getColumnArea() const;

    // --- Data layer (declared in the order they must be created) ---
    FileManager fileManager;
    AppConfig config;
    EventHub events;
    Session session;
    TextStore textStore;
    ImageStore imageStore;
    UserManager users;
    GroupManager groups;
    VisibilityRule visibility;
    PostManager posts;
    ChatManager chats;
    StoryManager stories;       // S1-S4 + R5 (stories.dat)
    SavedManager saved;         // P8 saved posts and collections (saved.dat)
    EventManager campusEvents;  // campus events (events.dat)
    MarketplaceManager market;  // campus marketplace (market.dat)
    StudyRoomManager rooms;     // study rooms and sessions (rooms.dat)
    LostFoundManager lostFound; // lost and found 2.0 (lostfound.dat)
    ModerationManager moderation; // anonymous posts, reports and review (moderation.dat, reports.txt)
    AnalyticsManager analytics;   // creator analytics: views, engagement, audience (analytics.dat)
    RecommendationEngine recommendations; // "For you" suggestions (reads the managers, no file)
    NotificationManager notifications;
    ActivityLog activityLog;
    SearchEngine search;
    BadgeManager badges;
    UsageClock usageClock;      // T5: counts the time in use, announces the reminder

    // The bundle of references handed to the UI.
    AppServices services;

    // Runs all screens, the top/bottom bars, the toast and the dialog.
    ScreenManager screenManager;

    // Empty when startup worked; otherwise the message shown instead of the
    // screens (D3). While it is set, nothing is saved, so a damaged file is
    // never overwritten.
    std::string startupError;
    bool saveErrorShown;
    std::string restoreMessage;   // D4: result of a restore at startup (shown once)
};
