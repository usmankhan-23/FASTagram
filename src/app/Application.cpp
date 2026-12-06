#include "app/Application.h"

#include <iostream>

#include "raylib.h"
#include "resource_dir.h"   // SearchAndSetResourceDir() from the Raylib QuickStart template
#include "core/ErrorState.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "models/Chat.h"
#include "models/Claim.h"
#include "models/Collection.h"
#include "models/Listing.h"
#include "models/StudySession.h"
#include "models/Comment.h"
#include "models/Group.h"
#include "models/Highlight.h"
#include "models/Message.h"
#include "models/Notification.h"
#include "models/Post.h"
#include "models/Relation.h"
#include "models/Story.h"
#include "services/SampleDataSeeder.h"
#include "ui/widgets/Fonts.h"
#include "ui/screens/ScreenTransition.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/Widget.h"

// The program's working folder becomes "resources" at startup (see startUp()).
// The data folder sits next to it in the project folder, so from inside
// "resources" its path is "../data/".
Application::Application()
    : fileManager("../data/"),
      textStore(fileManager),
      users(events),
      groups(events),
      visibility(users, groups),
      posts(events, users, groups, visibility, imageStore),
      chats(events, users, imageStore),
      stories(events, users, visibility, imageStore),
      saved(events, posts, visibility),
      campusEvents(events, posts, users, visibility),
      market(events, users, chats, imageStore),
      rooms(events, groups, users),
      lostFound(events, posts, users, visibility),
      moderation(events, posts, users, visibility),
      analytics(posts, users, saved),
      recommendations(posts, users, visibility, saved, campusEvents, market, rooms, analytics),
      notifications(users),
      activityLog(textStore),
      search(users, posts, visibility),
      badges(posts),
      services(session, events, users, posts, groups, chats, stories, notifications, search,
               imageStore, textStore, visibility, badges, usageClock, *this, saved,
               campusEvents, market, rooms, lostFound, moderation, analytics, recommendations),
      screenManager(services),
      startupError(""),
      saveErrorShown(false)
{
    // The LISTENER ARRANGEMENT: these objects hear every event published
    // by the managers. (The hub does not own them; this Application does.)
    events.addListener(&posts);           // removes a deleted account's posts
    events.addListener(&groups);          // ... and memberships
    events.addListener(&chats);           // ... and chats
    events.addListener(&stories);         // ... and stories and highlights
    events.addListener(&saved);           // ... saved posts (after the posts are gone)
    events.addListener(&campusEvents);    // ... event details and check-ins
    events.addListener(&market);          // ... listings, interest and reservations
    events.addListener(&rooms);           // ... session attendance and study minutes
    events.addListener(&lostFound);       // ... item details and claims
    events.addListener(&moderation);      // ... reports and moderation standing
    events.addListener(&analytics);       // likes, comments, shares, saves, follows for creator analytics
    events.addListener(&notifications);   // N1: events become notifications
    events.addListener(&activityLog);     // N3: every event becomes a log line

    // Pictures are only deleted when neither posts nor messages use them.
    imageStore.addImageUser(&posts);
    imageStore.addImageUser(&chats);
    imageStore.addImageUser(&stories);    // stories AND highlights keep their pictures
    imageStore.addImageUser(&market);     // listing pictures

    // T5: the clock announces the usage reminder; the ScreenManager shows it.
    usageClock.addListener(&screenManager);

    // F6: the bottom bar's unread badge hears about every notification change.
    notifications.addObserver(&screenManager);
}

void Application::run()
{
    startUp();

    // The main loop: one pass = one frame on screen.
    // WindowShouldClose() becomes true when the user closes the window.
    while (!WindowShouldClose())
    {
        // 1. Input: widgets read the mouse and keyboard.
        Widget::beginFrame();
        screenManager.update(getColumnArea());

        // 2. Time-based work: the practice bot answers (M6).
        chats.update(Time::now());

        // S3: stories expire 24 hours after they were posted. The real clock
        // is compared with each story's stored expiry time every frame.
        stories.update(Time::now());

        // T5: time in use counts only while the window is not minimised.
        if (!IsWindowMinimized())
        {
            usageClock.tick(GetFrameTime());
        }

        // 3. Save whatever changed this frame (D1).
        saveChangedData();

        // 4. Drawing.
        BeginDrawing();
        drawFrame();
        Widget::endFrame();   // tooltip on top + mouse cursor
        EndDrawing();
    }

    shutDown();
}

void Application::startUp()
{
    // Window settings from the handbook: resizable, 480 x 820 by default,
    // never smaller than 360 x 640.
    // 4x multisampling (MSAA) smooths the edges of circles, rings and rounded
    // shapes. It must be requested before the window is created.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT);
    InitWindow(DEFAULT_WINDOW_WIDTH, DEFAULT_WINDOW_HEIGHT, "FASTagram");
    SetWindowMinSize(MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT);
    SetTargetFPS(60);

    // By default raylib closes the window when Esc is pressed. In FASTagram
    // Esc means "cancel / go back", so we switch that off.
    SetExitKey(KEY_NULL);

    // Find the "resources" folder and make it the working folder, so files
    // can be loaded with short paths.
    bool resourcesFound = SearchAndSetResourceDir("resources");
    Fonts::load();

    // Window and taskbar icon: our own app mark. raylib copies the picture,
    // so it can be freed straight away. If the file is missing, the window
    // simply keeps the icon built into the .exe.
    Image windowIcon = LoadImage("images/app_icon.png");
    if (IsImageValid(windowIcon))
    {
        SetWindowIcon(windowIcon);
        UnloadImage(windowIcon);
    }

    if (!resourcesFound)
    {
        startupError = "Could not find the resources folder.";
        std::cout << "[FASTagram] Startup problem: " << startupError << std::endl;
        screenManager.setStartupError(startupError);
        return;
    }

    // D3: every file problem is reported (ErrorState) and travels back to this
    // ONE place, where it becomes a clear message instead of a crash.
    fileManager.prepareDataFolder();
    if (!ErrorState::hasError())
    {
        // Repair any save that was interrupted last time BEFORE loading.
        fileManager.restoreMissingFilesFromBackups();
    }
    if (!ErrorState::hasError())
    {
        // D4: a restore scheduled last time is carried out now, BEFORE loading.
        applyScheduledRestore();
    }
    if (!ErrorState::hasError())
    {
        loadAllData();
    }
    if (ErrorState::hasError())
    {
        std::string problem = ErrorState::getMessage();
        ErrorState::clear();
        startupError = problem +
                       " The data files were not changed. Fix or remove the damaged file "
                       "in the data folder and start FASTagram again.";
        std::cout << "[FASTagram] Startup problem: " << problem << std::endl;
    }
    else
    {
        std::cout << "[FASTagram] Data loaded from " << fileManager.getFilePath("") << std::endl;
    }
    screenManager.setStartupError(startupError);
    if (!restoreMessage.empty())
    {
        screenManager.showToast(restoreMessage, "OK", nullptr, 0, 12.0f);
    }
}

void Application::loadAllData()
{
    // 1. config.txt is read before anything else (theme, window, next Ids).
    textStore.loadConfig(config);
    if (ErrorState::hasError())
    {
        return;   // a damaged config.txt: the startup check shows it
    }
    Theme::setDarkMode(config.isDarkMode());
    usageClock.setLimitMinutes(config.getUsageLimitMinutes());   // T5
    SetWindowSize(config.getWindowWidth(), config.getWindowHeight());
    Account::setNextId(config.getNextId("account"));
    Post::setNextId(config.getNextId("post"));
    Comment::setNextId(config.getNextId("comment"));
    Chat::setNextId(config.getNextId("chat"));
    Message::setNextId(config.getNextId("message"));
    Notification::setNextId(config.getNextId("notification"));
    Group::setNextId(config.getNextId("group"));
    Relation::setNextId(config.getNextId("relation"));
    Story::setNextId(config.getNextId("story"));
    Highlight::setNextId(config.getNextId("highlight"));
    Collection::setNextId(config.getNextId("collection"));
    Listing::setNextId(config.getNextId("listing"));
    StudySession::setNextId(config.getNextId("session"));
    Claim::setNextId(config.getNextId("claim"));

    // 2. The binary files. "fileName" remembers which file is being read,
    //    so a problem message can say which file is damaged.
    std::string fileName = "users.dat";
    loadDataFiles(fileName);
    if (ErrorState::hasError())
    {
        // Make sure the message names the damaged file.
        std::string message = ErrorState::getMessage();
        if (message.find(fileName) == std::string::npos)
        {
            message = fileName + ": " + message;
        }
        ErrorState::clear();
        ErrorState::report(ErrorState::FILE, message);
    }
}

void Application::loadDataFiles(std::string& fileName)
{
    // Accounts come first, because everything else refers to accounts by Id.
    bool haveAccounts = users.loadAccounts(fileManager);
    if (ErrorState::hasError())
    {
        return;   // users.dat is damaged: never replace it with sample data
    }
    if (!haveAccounts)
    {
        // No users.dat: either the very first run, or the file went missing.
        bool otherFiles = fileManager.fileExists("posts.dat");
        if (ErrorState::hasError())
        {
            return;
        }
        if (otherFiles)
        {
            ErrorState::report(ErrorState::FILE, "users.dat is missing, but other data files exist.");
            return;
        }
        std::cout << "[FASTagram] First run: creating the sample data." << std::endl;
        SampleDataSeeder::seed(services);
        saveAllData();
        return;
    }
    fileName = "follows.dat";
    users.loadRelations(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "groups.dat";
    groups.loadGroups(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "posts.dat";
    posts.loadPosts(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "comments.dat";
    posts.loadComments(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "messages.dat";
    chats.loadMessages(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "notifications.dat";
    notifications.loadNotifications(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    // stories.dat came later: older data simply has none (not an error).
    fileName = "stories.dat";
    stories.loadStories(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    // The campus features came later still: each file is optional.
    fileName = "saved.dat";
    saved.loadSaved(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "events.dat";
    campusEvents.loadEvents(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "market.dat";
    market.loadListings(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "rooms.dat";
    rooms.loadRooms(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "lostfound.dat";
    lostFound.loadItems(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "moderation.dat";
    moderation.loadModeration(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    fileName = "analytics.dat";
    analytics.loadAnalytics(fileManager, Time::now());
    if (ErrorState::hasError())
    {
        return;
    }
    // S3: stories that expired while the program was closed go right away,
    // so they can never be shown again after a restart.
    int expired = stories.removeExpired(Time::now());
    if (expired > 0)
    {
        std::cout << "[FASTagram] " << expired << " expired stories removed." << std::endl;
    }

    // 3. tags.txt is only an index: if it is damaged it is rebuilt.
    if (!posts.loadTags(textStore))
    {
        std::cout << "[FASTagram] tags.txt was missing or damaged and has been rebuilt." << std::endl;
    }
}

void Application::updateConfig()
{
    config.setDarkMode(Theme::isDarkMode());
    config.setUsageLimitMinutes(usageClock.getLimitMinutes());   // T5
    config.setNextId("account", Account::getNextId());
    config.setNextId("post", Post::getNextId());
    config.setNextId("comment", Comment::getNextId());
    config.setNextId("chat", Chat::getNextId());
    config.setNextId("message", Message::getNextId());
    config.setNextId("notification", Notification::getNextId());
    config.setNextId("group", Group::getNextId());
    config.setNextId("relation", Relation::getNextId());
    config.setNextId("story", Story::getNextId());
    config.setNextId("highlight", Highlight::getNextId());
    config.setNextId("collection", Collection::getNextId());
    config.setNextId("listing", Listing::getNextId());
    config.setNextId("session", StudySession::getNextId());
    config.setNextId("claim", Claim::getNextId());
}

void Application::saveChangedData()
{
    if (!startupError.empty())
    {
        return;   // never overwrite files that could not be loaded
    }

    // Each save runs only while no error is waiting: the first failure stops
    // the rest, just as before.
    bool savedSomething = false;
    if (!ErrorState::hasError() && users.haveAccountsChanged())
    {
        users.saveAccounts(fileManager);
        if (!ErrorState::hasError())
        {
            textStore.saveUsersIndex(users.getAccounts());
        }
        savedSomething = true;
    }
    if (!ErrorState::hasError() && users.haveRelationsChanged())
    {
        users.saveRelations(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && groups.haveGroupsChanged())
    {
        groups.saveGroups(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && posts.havePostsChanged())
    {
        posts.savePosts(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && posts.haveCommentsChanged())
    {
        posts.saveComments(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && posts.haveTagsChanged())
    {
        posts.saveTags(textStore);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && chats.haveMessagesChanged())
    {
        chats.saveMessages(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && notifications.haveNotificationsChanged())
    {
        notifications.saveNotifications(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && stories.haveStoriesChanged())
    {
        stories.saveStories(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && saved.haveSavedChanged())
    {
        saved.saveSaved(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && campusEvents.haveEventsChanged())
    {
        campusEvents.saveEvents(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && market.haveListingsChanged())
    {
        market.saveListings(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && rooms.haveRoomsChanged())
    {
        rooms.saveRooms(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && lostFound.haveItemsChanged())
    {
        lostFound.saveItems(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && moderation.haveModerationChanged())
    {
        moderation.saveModeration(fileManager);
        savedSomething = true;
    }
    if (!ErrorState::hasError() && analytics.haveAnalyticsChanged())
    {
        analytics.saveAnalytics(fileManager);
        savedSomething = true;
    }

    // New records use up Ids, and the theme (T1) or the usage reminder (T5)
    // may have been changed: config.txt is written whenever one changed.
    if (!ErrorState::hasError() &&
        (savedSomething || config.isDarkMode() != Theme::isDarkMode() ||
         config.getUsageLimitMinutes() != usageClock.getLimitMinutes()))
    {
        updateConfig();
        textStore.saveConfig(config);
    }

    if (ErrorState::hasFileError())
    {
        std::string problem = ErrorState::getMessage();
        ErrorState::clear();
        std::cout << "[FASTagram] Could not save: " << problem << std::endl;
        if (!saveErrorShown)
        {
            screenManager.showToast(std::string("Could not save: ") + problem);
            saveErrorShown = true;
        }
    }
}

// Saves every file in turn and stops at the first one that fails (the
// problem stays reported for the caller).
void Application::saveAllData()
{
    users.saveAccounts(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    textStore.saveUsersIndex(users.getAccounts());
    if (ErrorState::hasError())
    {
        return;
    }
    users.saveRelations(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    groups.saveGroups(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    posts.savePosts(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    posts.saveComments(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    posts.saveTags(textStore);
    if (ErrorState::hasError())
    {
        return;
    }
    chats.saveMessages(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    notifications.saveNotifications(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    stories.saveStories(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    saved.saveSaved(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    campusEvents.saveEvents(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    market.saveListings(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    rooms.saveRooms(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    lostFound.saveItems(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    moderation.saveModeration(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    analytics.saveAnalytics(fileManager);
    if (ErrorState::hasError())
    {
        return;
    }
    updateConfig();
    textStore.saveConfig(config);
}

Rectangle Application::getColumnArea() const
{
    float screenWidth = static_cast<float>(GetScreenWidth());
    float screenHeight = static_cast<float>(GetScreenHeight());

    // The app is drawn inside a column that is at most 480 px wide.
    // On a wide window the column is centred; on a narrow one it fills the width.
    float columnWidth = static_cast<float>(COLUMN_WIDTH);
    if (screenWidth < columnWidth)
    {
        columnWidth = screenWidth;
    }
    float columnX = (screenWidth - columnWidth) / 2.0f;

    Rectangle column = { columnX, 0.0f, columnWidth, screenHeight };
    return column;
}

void Application::drawFrame() const
{
    // Colours always come from the current theme, so switching between
    // light and dark changes the whole window in the same frame.
    const Theme& theme = Theme::current();
    Rectangle column = getColumnArea();

    ClearBackground(Widget::toRaylib(theme.getBackdrop()));
    DrawRectangleRec(column, Widget::toRaylib(theme.getBackground()));

    // The screens, bars, toast and dialog (or the startup problem, D3).
    screenManager.draw(column);
}

void Application::shutDown()
{
    // Close every screen first: a delete that is still waiting for "Undo"
    // (I7) becomes final now, so it is included in the last save.
    screenManager.closeAllScreens();

    if (startupError.empty())
    {
        // Remember the window size for next time (not the full-screen size).
        if (!IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) && !IsWindowFullscreen())
        {
            config.setWindowSize(GetScreenWidth(), GetScreenHeight());
        }
        // D1: "written once more when it closes".
        saveAllData();
        if (ErrorState::hasError())
        {
            std::cout << "[FASTagram] Could not save on exit: " << ErrorState::getMessage() << std::endl;
            ErrorState::clear();
        }
        else
        {
            std::cout << "[FASTagram] All data saved." << std::endl;
        }
    }

    TextureCache::unloadAll();   // textures live in graphics memory
    ScreenTransition::unloadTextures();   // render textures live in graphics memory
    Fonts::unload();
    CloseWindow();
}

// ---------------------------------------------------------------------------
// D4: backup and restore (the BackupController interface)
// ---------------------------------------------------------------------------

std::string Application::makeBackup()
{
    if (!startupError.empty())
    {
        ErrorState::report(ErrorState::FILE, "The data could not be loaded, so it cannot be backed up.");
        return "";
    }
    saveAllData();                       // the backup holds everything, saved just now
    if (ErrorState::hasError())
    {
        return "";
    }
    return fileManager.createBackup();   // the FileManager does the copying
}

DynamicArray<std::string> Application::listBackups() const
{
    return fileManager.listBackups();
}

void Application::scheduleRestore(const std::string& backupName)
{
    fileManager.validateBackup(backupName);   // files, headers and records
    if (ErrorState::hasError())
    {
        return;
    }
    checkBackupLoads(backupName);              // and the objects themselves
    if (ErrorState::hasError())
    {
        return;
    }
    fileManager.scheduleRestore(backupName);
}

std::string Application::getScheduledRestore() const
{
    return fileManager.getScheduledRestore();
}

void Application::cancelScheduledRestore()
{
    fileManager.cancelScheduledRestore();
}

// A trial load: the backup is read by FRESH managers that are thrown away
// afterwards, so a backup whose records cannot be loaded is refused before
// any current data is touched. (Loading never writes a file.)
void Application::checkBackupLoads(const std::string& backupName) const
{
    FileManager backupFiles(fileManager.getBackupFolderPath(backupName));
    TextStore backupText(backupFiles);
    AppConfig backupConfig;
    EventHub trialEvents;
    UserManager trialUsers(trialEvents);
    GroupManager trialGroups(trialEvents);
    VisibilityRule trialVisibility(trialUsers, trialGroups);
    ImageStore trialImages;
    PostManager trialPosts(trialEvents, trialUsers, trialGroups, trialVisibility, trialImages);
    ChatManager trialChats(trialEvents, trialUsers, trialImages);
    NotificationManager trialNotifications(trialUsers);
    StoryManager trialStories(trialEvents, trialUsers, trialVisibility, trialImages);
    SavedManager trialSaved(trialEvents, trialPosts, trialVisibility);
    EventManager trialCampusEvents(trialEvents, trialPosts, trialUsers, trialVisibility);
    MarketplaceManager trialMarket(trialEvents, trialUsers, trialChats, trialImages);
    StudyRoomManager trialRooms(trialEvents, trialGroups, trialUsers);
    LostFoundManager trialLostFound(trialEvents, trialPosts, trialUsers, trialVisibility);
    ModerationManager trialModeration(trialEvents, trialPosts, trialUsers, trialVisibility);
    AnalyticsManager trialAnalytics(trialPosts, trialUsers, trialSaved);

    // Each step runs only while nothing has failed; "fileName" names the
    // file being read, for the message.
    std::string fileName = "config.txt";
    backupText.loadConfig(backupConfig);
    if (!ErrorState::hasError())
    {
        fileName = "users.dat";
        bool found = trialUsers.loadAccounts(backupFiles);
        if (!ErrorState::hasError() && !found)
        {
            ErrorState::report(ErrorState::FILE, "the file is missing.");
        }
    }
    if (!ErrorState::hasError())
    {
        fileName = "follows.dat";
        trialUsers.loadRelations(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "groups.dat";
        trialGroups.loadGroups(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "posts.dat";
        trialPosts.loadPosts(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "comments.dat";
        trialPosts.loadComments(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "messages.dat";
        trialChats.loadMessages(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "notifications.dat";
        trialNotifications.loadNotifications(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "stories.dat";   // optional: a missing file is fine
        trialStories.loadStories(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "saved.dat";     // optional, like every later file
        trialSaved.loadSaved(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "events.dat";
        trialCampusEvents.loadEvents(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "market.dat";
        trialMarket.loadListings(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "rooms.dat";
        trialRooms.loadRooms(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "lostfound.dat";
        trialLostFound.loadItems(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "moderation.dat";
        trialModeration.loadModeration(backupFiles);
    }
    if (!ErrorState::hasError())
    {
        fileName = "analytics.dat";
        trialAnalytics.loadAnalytics(backupFiles, Time::now());
    }
    if (ErrorState::hasError())
    {
        std::string problem = ErrorState::getMessage();
        ErrorState::clear();
        ErrorState::report(ErrorState::FILE, "The backup's " + fileName + " cannot be loaded: " + problem);
    }
}

// Called at startup, before loading. A restore that fails leaves the current
// data as it was (the FileManager puts its safety copy back).
void Application::applyScheduledRestore()
{
    std::string backupName = fileManager.getScheduledRestore();
    if (backupName.empty())
    {
        return;
    }
    fileManager.validateBackup(backupName);
    if (!ErrorState::hasError())
    {
        checkBackupLoads(backupName);
    }
    std::string safetyName = "";
    if (!ErrorState::hasError())
    {
        safetyName = fileManager.applyRestore(backupName);
    }
    if (!ErrorState::hasError())
    {
        fileManager.cancelScheduledRestore();   // only removed once the restore is complete
    }
    if (!ErrorState::hasError())
    {
        restoreMessage = "Backup restored. The data you had before is kept as a safety copy (" + safetyName + ").";
        std::cout << "[FASTagram] Restored backup " << backupName << "; safety copy " << safetyName << std::endl;
    }
    else
    {
        // The backup was refused or the restore failed: the current data is
        // kept, and the restore is not tried again.
        std::string problem = ErrorState::getMessage();
        ErrorState::clear();
        fileManager.cancelScheduledRestore();
        restoreMessage = std::string("The backup was not restored: ") + problem;
        std::cout << "[FASTagram] Restore of " << backupName << " failed: " << problem << std::endl;
    }
}
