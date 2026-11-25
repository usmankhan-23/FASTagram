#pragma once

#include <istream>
#include <map>
#include <ostream>
#include <string>

// AppConfig holds the settings kept in config.txt (handbook section 5):
// the theme, the window size, the next free Id of each record kind and the
// usage limit. config.txt is read BEFORE anything else at startup.
//
// The file is plain text, one "name=value" per line, so a person can open
// and edit it:
//     theme=dark
//     window_width=480
//     next_post_id=31
//
// The text format is written and read with STREAM OPERATORS (non-member
// operator<< and operator>>), so saving is simply  file << config;
// A damaged line (for example "window_width=abc") throws a FileException.
class AppConfig
{
public:
    AppConfig();

    bool isDarkMode() const;
    void setDarkMode(bool dark);

    int getWindowWidth() const;
    int getWindowHeight() const;
    void setWindowSize(int width, int height);

    // Usage limit in minutes (0 = no limit). Kept because the handbook
    // lists it in config.txt; the reminder itself (T5) is an Advanced
    // feature that this project did not choose.
    int getUsageLimitMinutes() const;

    // Next free Id for a record kind, e.g. "account", "post".
    // Returns 1 if the kind has never been saved.
    int getNextId(const std::string& kind) const;
    void setNextId(const std::string& kind, int nextId);

    friend std::ostream& operator<<(std::ostream& out, const AppConfig& config);
    friend std::istream& operator>>(std::istream& in, AppConfig& config);

private:
    static int toNumber(const std::string& name, const std::string& text);

    bool darkMode;
    int windowWidth;
    int windowHeight;
    int usageLimitMinutes;
    std::map<std::string, int> nextIds;
};
