#pragma once

#include <string>

// NativeFilePicker - bonus item B10 (native file picker).
//
// raylib has no "Open file" dialog, so this small wrapper shows the normal
// Windows "Open" dialog (the Windows common dialogs, comdlg32). It plugs into
// feature C2 (pick a picture): the New post screen hands the chosen path to
// the SAME import function that drag-and-drop uses, so the picture is read
// by the ImageStore exactly like a dropped file.
//
// WHY A WRAPPER CLASS: the Windows header <windows.h> and raylib.h both
// define names such as Rectangle, CloseWindow and DrawText, so they can never
// be included in the same .cpp file. This header therefore uses only standard
// C++ types, and only NativeFilePicker.cpp includes <windows.h>. The rest of
// the program never sees any Windows code.
//
// All functions are STATIC: there is nothing to remember between calls.
class NativeFilePicker
{
public:
    // Shows the Windows "Open" dialog for PNG and JPG pictures.
    //   ownerWindow - the program's window (raylib's GetWindowHandle()), so
    //                 the dialog stays in front of it until it is closed.
    //   title       - the dialog's title bar text (UTF-8), so each caller
    //                 can say what the picture is for (post, story, ...).
    // Returns true and fills "chosenPath" (UTF-8 text) if a file was chosen;
    // returns false if the user pressed Cancel or the dialog failed.
    // The program's working folder is NOT changed (see the .cpp file).
    static bool choosePicture(void* ownerWindow, std::string& chosenPath,
                              const std::string& title = "Choose a picture for your post");

    // B1: the same dialog for videos (MP4, MOV, M4V, WMV, AVI).
    static bool chooseVideo(void* ownerWindow, std::string& chosenPath,
                            const std::string& title = "Choose a video");
};
