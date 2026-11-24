#include "app/Application.h"

#include <iostream>

#include "raylib.h"
#include "resource_dir.h"   // SearchAndSetResourceDir() from the Raylib QuickStart template
#include "core/FileException.h"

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
    // (Esc also closes it for now; in Stage 2 Esc will mean "go back".)
    while (!WindowShouldClose())
    {
        BeginDrawing();
        drawFrame();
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

    // Find the "resources" folder and make it the working folder, so files
    // can be loaded with short paths. This works whether the program is
    // started from Visual Studio or directly from bin/Debug.
    if (!SearchAndSetResourceDir("resources"))
    {
        startupError = "Could not find the resources folder.";
        std::cout << "[FASTagram] Startup problem: " << startupError << std::endl;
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
}

void Application::drawFrame() const
{
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();

    // The app is drawn inside a column that is at most 480 px wide.
    // On a wide window the column is centred; on a narrow one it fills the width.
    int columnWidth = COLUMN_WIDTH;
    if (screenWidth < columnWidth)
    {
        columnWidth = screenWidth;
    }
    int columnX = (screenWidth - columnWidth) / 2;

    ClearBackground(LIGHTGRAY);
    DrawRectangle(columnX, 0, columnWidth, screenHeight, RAYWHITE);

    // Title, centred inside the column. MeasureText tells us how wide
    // the text will be, so we can work out where it should start.
    const char* title = "FASTagram";
    int titleWidth = MeasureText(title, 40);
    DrawText(title, columnX + (columnWidth - titleWidth) / 2, 80, 40, DARKGRAY);

    const char* subtitle = "Stage 1: foundation ready";
    int subtitleWidth = MeasureText(subtitle, 20);
    DrawText(subtitle, columnX + (columnWidth - subtitleWidth) / 2, 140, 20, GRAY);

    // If startup failed, show the problem in the window as well.
    if (!startupError.empty())
    {
        DrawText("Startup problem:", columnX + 20, 200, 20, RED);
        DrawText(startupError.c_str(), columnX + 20, 230, 10, RED);
    }
}

void Application::shutDown()
{
    // Later stages will save all data here before closing.
    CloseWindow();
}
