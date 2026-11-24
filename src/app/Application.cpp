#include "app/Application.h"

#include <iostream>

#include "raylib.h"
#include "resource_dir.h"   // SearchAndSetResourceDir() from the Raylib QuickStart template
#include "core/FileException.h"
#include "core/Theme.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

// The program's working folder becomes "resources" at startup (see startUp()).
// The data folder sits next to it in the project folder, so from inside
// "resources" its path is "../data/".
Application::Application()
    : fileManager("../data/"),
      startupError("")
{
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

        // 2. Drawing.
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
    // never smaller than 360 x 640. VSYNC keeps drawing smooth, and HIGHDPI
    // (kept from the Raylib QuickStart template) makes the window look sharp
    // on screens that use Windows display scaling.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);
    InitWindow(DEFAULT_WINDOW_WIDTH, DEFAULT_WINDOW_HEIGHT, "FASTagram");
    SetWindowMinSize(MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT);
    SetTargetFPS(60);

    // By default raylib closes the window when Esc is pressed. In FASTagram
    // Esc means "cancel / go back", so we switch that off. (KEY_NULL = no key.)
    SetExitKey(KEY_NULL);

    // Find the "resources" folder and make it the working folder, so files
    // can be loaded with short paths. This works whether the program is
    // started from Visual Studio or directly from bin/Debug.
    bool resourcesFound = SearchAndSetResourceDir("resources");

    // Load Inter from resources/fonts (falls back to the built-in font if
    // the files cannot be found).
    Fonts::load();

    if (!resourcesFound)
    {
        startupError = "Could not find the resources folder.";
        std::cout << "[FASTagram] Startup problem: " << startupError << std::endl;
        screenManager.setStartupError(startupError);
        return;
    }

    // Prepare the data folder. Any file problem is caught here, in one place,
    // and turned into a message instead of crashing the program.
    try
    {
        fileManager.prepareDataFolder();

        // Repair any save that was interrupted last time (for example by a
        // crash or power cut), BEFORE any data file is loaded.
        fileManager.restoreMissingFilesFromBackups();

        // Later stages load config.txt and the .dat files here, after the
        // backups have been restored.

        std::cout << "[FASTagram] Data folder ready: " << fileManager.getFilePath("") << std::endl;
    }
    catch (const FileException& problem)
    {
        startupError = problem.what();
        std::cout << "[FASTagram] Startup problem: " << startupError << std::endl;
    }

    // Feature D3: if anything went wrong, the screen manager shows a clear
    // message instead of the normal screens.
    screenManager.setStartupError(startupError);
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
    // Later stages will save all data here before closing.
    Fonts::unload();   // fonts live in graphics memory, so free them before the window closes
    CloseWindow();
}
