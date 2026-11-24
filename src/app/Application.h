#pragma once

#include <string>

#include "raylib.h"
#include "services/FileManager.h"
#include "ui/screens/ScreenManager.h"

// Application is the top of the program (the App layer).
// Its job, as described in the handbook:
//   - create the managers (so far the FileManager and the ScreenManager),
//   - open the window,
//   - run the main loop until the window is closed.
//
// Later stages will add the other managers (UserManager, PostManager, ...)
// here. main.cpp only creates an Application and calls run(), so main.cpp
// stays tiny.
//
// OOP concept - COMPOSITION: an Application "has a" FileManager and a
// ScreenManager. They are normal member objects, so they are created
// together with the Application and destroyed automatically when it ends.
class Application
{
public:
    Application();

    // Opens the window, runs the main loop and closes everything at the end.
    void run();

private:
    // Window sizes required by the handbook (section 3.2).
    // STATIC CONST members: one shared value for the whole class.
    static const int DEFAULT_WINDOW_WIDTH = 480;
    static const int DEFAULT_WINDOW_HEIGHT = 820;
    static const int MIN_WINDOW_WIDTH = 360;
    static const int MIN_WINDOW_HEIGHT = 640;
    static const int COLUMN_WIDTH = 480;   // wide windows keep a centred 480 px column

    void startUp();
    void drawFrame() const;   // const: drawing only reads the Application
    void shutDown();

    // The centred app column for the current window size: at most 480 px
    // wide, centred on wide windows, full width on narrow ones.
    Rectangle getColumnArea() const;

    FileManager fileManager;

    // Runs all screens, the top/bottom bars, the toast and the dialog.
    // COMPOSITION: it is created and destroyed together with the Application.
    ScreenManager screenManager;

    // Empty when startup worked. Otherwise holds a message that is shown
    // in the window instead of crashing (the start of feature D3).
    std::string startupError;
};
