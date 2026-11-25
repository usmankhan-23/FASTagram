#pragma once

#include <string>

#include "raylib.h"
#include "core/AppConfig.h"
#include "core/EventHub.h"
#include "core/Session.h"
#include "services/ActivityLog.h"
#include "services/AppServices.h"
#include "services/BadgeManager.h"
#include "services/ChatManager.h"
#include "services/FileManager.h"
#include "services/GroupManager.h"
#include "services/ImageStore.h"
#include "services/NotificationManager.h"
#include "services/PostManager.h"
#include "services/SearchEngine.h"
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
class Application
{
public:
    Application();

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
    NotificationManager notifications;
    ActivityLog activityLog;
    SearchEngine search;
    BadgeManager badges;

    // The bundle of references handed to the UI.
    AppServices services;

    // Runs all screens, the top/bottom bars, the toast and the dialog.
    ScreenManager screenManager;

    // Empty when startup worked; otherwise the message shown instead of the
    // screens (D3). While it is set, nothing is saved, so a damaged file is
    // never overwritten.
    std::string startupError;
    bool saveErrorShown;
};
