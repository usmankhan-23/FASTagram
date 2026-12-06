#include "ui/widgets/NativeFilePicker.h"

// IMPORTANT: this is the ONLY file that includes <windows.h> for B10.
// It must never include raylib.h or any header that does (see the header).
// WIN32_LEAN_AND_MEAN leaves out rarely used parts of Windows; NOMINMAX stops
// Windows from defining min/max macros that break std::min/std::max.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>

// Longest path the dialog may return (in UTF-16 characters).
static const int PATH_BUFFER_LENGTH = 1024;

// Windows gives file names as UTF-16 (wchar_t). The rest of FASTagram uses
// UTF-8 std::string, so the text is converted. WideCharToMultiByte is called
// twice: first to ask how many bytes are needed, then to convert.
static std::string toUtf8(const wchar_t* text)
{
    int bytes = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (bytes <= 1)
    {
        return "";   // empty text, or the conversion failed
    }
    std::string result(static_cast<std::size_t>(bytes), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, &result[0], bytes, nullptr, nullptr);
    result.resize(static_cast<std::size_t>(bytes - 1));   // drop the final '\0'
    return result;
}

// The other direction: UTF-8 text (FASTagram) to UTF-16 (Windows), for the
// dialog's title. Also called twice: size first, then the conversion.
static std::wstring toUtf16(const std::string& text)
{
    int characters = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    if (characters <= 1)
    {
        return L"";
    }
    std::wstring result(static_cast<std::size_t>(characters), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, &result[0], characters);
    result.resize(static_cast<std::size_t>(characters - 1));   // drop the final '\0'
    return result;
}

// Shared by choosePicture() and chooseVideo(): only the list of file types
// (the "filter") is different.
static bool chooseFile(void* ownerWindow, std::string& chosenPath, const std::string& title,
                       const wchar_t* filter)
{
    wchar_t fileName[PATH_BUFFER_LENGTH] = { 0 };   // the dialog writes the chosen path here
    std::wstring wideTitle = toUtf16(title);        // must live until the dialog closes

    OPENFILENAMEW dialog = {};                       // every field starts at zero
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = static_cast<HWND>(ownerWindow);
    // Pairs of "description\0pattern\0", ending with an extra \0.
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = fileName;
    dialog.nMaxFile = PATH_BUFFER_LENGTH;
    dialog.lpstrTitle = wideTitle.empty() ? nullptr : wideTitle.c_str();   // nullptr = Windows' own "Open"
    // OFN_NOCHANGEDIR is essential: without it Windows changes the program's
    // working folder to the folder the user browsed to, and every relative
    // path in FASTagram ("../data/", fonts, images) would stop working.
    dialog.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;

    // The dialog is MODAL: this call waits until the user picks or cancels.
    if (!GetOpenFileNameW(&dialog))
    {
        return false;   // Cancel, or the dialog could not open
    }
    chosenPath = toUtf8(fileName);
    return !chosenPath.empty();
}

bool NativeFilePicker::choosePicture(void* ownerWindow, std::string& chosenPath, const std::string& title)
{
    return chooseFile(ownerWindow, chosenPath, title, L"Pictures (*.png, *.jpg, *.jpeg)\0*.png;*.jpg;*.jpeg\0");
}

bool NativeFilePicker::chooseVideo(void* ownerWindow, std::string& chosenPath, const std::string& title)
{
    return chooseFile(ownerWindow, chosenPath, title,
                      L"Videos (*.mp4, *.mov, *.m4v, *.wmv, *.avi)\0*.mp4;*.mov;*.m4v;*.wmv;*.avi\0");
}
