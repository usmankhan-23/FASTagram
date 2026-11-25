#pragma once

#include <map>
#include <string>
#include <vector>

#include "core/AppConfig.h"
#include "core/InteractionEvent.h"
#include "models/Account.h"
#include "services/FileManager.h"

class ProfileSummary;

// TextStore is the ONE class that owns every TEXT file format (feature D2):
//   config.txt       - settings, read before anything else
//   users_index.txt  - one line per account: username, roll number, Id
//   tags.txt         - a hashtag followed by the Ids of its posts
//   activity.log     - one line per important action, appended (N3)
//   export_<name>.txt- a profile summary written on request (D5)
//
// Text is written with STREAM INSERTION (operator<<), e.g. "out << config;".
// A damaged file raises a FileException; all of them are caught in one place
// (the Application's startup check, D3).
//
// Text files are meant to be read by people, so they are plain and simple.
class TextStore
{
public:
    explicit TextStore(const FileManager& fileManager);

    // config.txt. Returns false if the file does not exist yet.
    bool loadConfig(AppConfig& config) const;
    void saveConfig(const AppConfig& config) const;

    // users_index.txt, rewritten whenever users.dat is saved.
    void saveUsersIndex(const std::vector<Account*>& accounts) const;

    // tags.txt. loadTags returns false if the file is missing; a damaged
    // file throws FileException (the PostManager then rebuilds it).
    bool loadTags(std::map<std::string, std::vector<int>>& tagIndex) const;
    void saveTags(const std::map<std::string, std::vector<int>>& tagIndex) const;

    // activity.log (N3): adds one line at the end of the file.
    void appendActivity(const InteractionEvent& event) const;
    // The last "maxLines" lines, newest first.
    std::vector<std::string> readRecentActivity(int maxLines) const;

    // D5: writes export_<username>.txt and returns its file name.
    std::string exportProfile(const ProfileSummary& summary, const std::string& username) const;

private:
    // Writes "text" to a temporary file, then swaps it in (safe saving).
    void saveTextFile(const std::string& fileName, const std::string& text) const;

    const FileManager& files;
};
