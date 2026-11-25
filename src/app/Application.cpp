#include "app/Application.h"

#include <iostream>

#include "raylib.h"
#include "resource_dir.h"   // SearchAndSetResourceDir() from the Raylib QuickStart template
#include "core/FileException.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "models/Chat.h"
#include "models/Comment.h"
#include "models/Group.h"
#include "models/Message.h"
#include "models/Notification.h"
#include "models/Post.h"
#include "models/Relation.h"
#include "services/SampleDataSeeder.h"
#include "ui/widgets/Fonts.h"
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
      notifications(users),
      activityLog(textStore),
      search(users, posts, visibility),
      badges(posts),
      services(session, events, users, posts, groups, chats, notifications, search,
               imageStore, textStore, visibility, badges),
      screenManager(services),
      startupError(""),
      saveErrorShown(false)
{
    // The LISTENER ARRANGEMENT: these objects hear every event published
    // by the managers. (The hub does not own them; this Application does.)
    events.addListener(&posts);           // removes a deleted account's posts
    events.addListener(&groups);          // ... and memberships
    events.addListener(&chats);           // ... and chats
    events.addListener(&notifications);   // N1: events become notifications
    events.addListener(&activityLog);     // N3: every event becomes a log line

    // Pictures are only deleted when neither posts nor messages use them.
    imageStore.addImageUser(&posts);
    imageStore.addImageUser(&chats);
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
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);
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

    if (!resourcesFound)
    {
        startupError = "Could not find the resources folder.";
        std::cout << "[FASTagram] Startup problem: " << startupError << std::endl;
        screenManager.setStartupError(startupError);
        return;
    }

    // D3: every file problem travels as an exception to this ONE place and
    // becomes a clear message instead of a crash.
    try
    {
        fileManager.prepareDataFolder();
        // Repair any save that was interrupted last time BEFORE loading.
        fileManager.restoreMissingFilesFromBackups();
        loadAllData();
        std::cout << "[FASTagram] Data loaded from " << fileManager.getFilePath("") << std::endl;
    }
    catch (const FileException& problem)
    {
        startupError = std::string(problem.what()) +
                       " The data files were not changed. Fix or remove the damaged file "
                       "in the data folder and start FASTagram again.";
        std::cout << "[FASTagram] Startup problem: " << problem.what() << std::endl;
    }
    screenManager.setStartupError(startupError);
}

void Application::loadAllData()
{
    // 1. config.txt is read before anything else (theme, window, next Ids).
    textStore.loadConfig(config);
    Theme::setDarkMode(config.isDarkMode());
    SetWindowSize(config.getWindowWidth(), config.getWindowHeight());
    Account::setNextId(config.getNextId("account"));
    Post::setNextId(config.getNextId("post"));
    Comment::setNextId(config.getNextId("comment"));
    Chat::setNextId(config.getNextId("chat"));
    Message::setNextId(config.getNextId("message"));
    Notification::setNextId(config.getNextId("notification"));
    Group::setNextId(config.getNextId("group"));
    Relation::setNextId(config.getNextId("relation"));

    // 2. The binary files. "fileName" remembers which file is being read,
    //    so a problem message can say which file is damaged.
    std::string fileName = "users.dat";
    try
    {
        loadDataFiles(fileName);
    }
    catch (const FileException& problem)
    {
        std::string message = problem.what();
        if (message.find(fileName) == std::string::npos)
        {
            message = fileName + ": " + message;
        }
        throw FileException(message);
    }
}

void Application::loadDataFiles(std::string& fileName)
{
    // Accounts come first, because everything else refers to accounts by Id.
    bool haveAccounts = users.loadAccounts(fileManager);
    if (!haveAccounts)
    {
        // No users.dat: either the very first run, or the file went missing.
        if (fileManager.fileExists("posts.dat"))
        {
            throw FileException("users.dat is missing, but other data files exist.");
        }
        std::cout << "[FASTagram] First run: creating the sample data." << std::endl;
        SampleDataSeeder::seed(services);
        saveAllData();
        return;
    }
    fileName = "follows.dat";
    users.loadRelations(fileManager);
    fileName = "groups.dat";
    groups.loadGroups(fileManager);
    fileName = "posts.dat";
    posts.loadPosts(fileManager);
    fileName = "comments.dat";
    posts.loadComments(fileManager);
    fileName = "messages.dat";
    chats.loadMessages(fileManager);
    fileName = "notifications.dat";
    notifications.loadNotifications(fileManager);

    // 3. tags.txt is only an index: if it is damaged it is rebuilt.
    if (!posts.loadTags(textStore))
    {
        std::cout << "[FASTagram] tags.txt was missing or damaged and has been rebuilt." << std::endl;
    }
}

void Application::updateConfig()
{
    config.setDarkMode(Theme::isDarkMode());
    config.setNextId("account", Account::getNextId());
    config.setNextId("post", Post::getNextId());
    config.setNextId("comment", Comment::getNextId());
    config.setNextId("chat", Chat::getNextId());
    config.setNextId("message", Message::getNextId());
    config.setNextId("notification", Notification::getNextId());
    config.setNextId("group", Group::getNextId());
    config.setNextId("relation", Relation::getNextId());
}

void Application::saveChangedData()
{
    if (!startupError.empty())
    {
        return;   // never overwrite files that could not be loaded
    }

    try
    {
        bool savedSomething = false;
        if (users.haveAccountsChanged())
        {
            users.saveAccounts(fileManager);
            textStore.saveUsersIndex(users.getAccounts());
            savedSomething = true;
        }
        if (users.haveRelationsChanged())
        {
            users.saveRelations(fileManager);
            savedSomething = true;
        }
        if (groups.haveGroupsChanged())
        {
            groups.saveGroups(fileManager);
            savedSomething = true;
        }
        if (posts.havePostsChanged())
        {
            posts.savePosts(fileManager);
            savedSomething = true;
        }
        if (posts.haveCommentsChanged())
        {
            posts.saveComments(fileManager);
            savedSomething = true;
        }
        if (posts.haveTagsChanged())
        {
            posts.saveTags(textStore);
            savedSomething = true;
        }
        if (chats.haveMessagesChanged())
        {
            chats.saveMessages(fileManager);
            savedSomething = true;
        }
        if (notifications.haveNotificationsChanged())
        {
            notifications.saveNotifications(fileManager);
            savedSomething = true;
        }

        // New records use up Ids, and the theme may have been switched (T1):
        // config.txt is written whenever either changed.
        if (savedSomething || config.isDarkMode() != Theme::isDarkMode())
        {
            updateConfig();
            textStore.saveConfig(config);
        }
    }
    catch (const FileException& problem)
    {
        std::cout << "[FASTagram] Could not save: " << problem.what() << std::endl;
        if (!saveErrorShown)
        {
            screenManager.showToast(std::string("Could not save: ") + problem.what());
            saveErrorShown = true;
        }
    }
}

void Application::saveAllData()
{
    users.saveAccounts(fileManager);
    textStore.saveUsersIndex(users.getAccounts());
    users.saveRelations(fileManager);
    groups.saveGroups(fileManager);
    posts.savePosts(fileManager);
    posts.saveComments(fileManager);
    posts.saveTags(textStore);
    chats.saveMessages(fileManager);
    notifications.saveNotifications(fileManager);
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
        try
        {
            saveAllData();
            std::cout << "[FASTagram] All data saved." << std::endl;
        }
        catch (const FileException& problem)
        {
            std::cout << "[FASTagram] Could not save on exit: " << problem.what() << std::endl;
        }
    }

    TextureCache::unloadAll();   // textures live in graphics memory
    Fonts::unload();
    CloseWindow();
}
