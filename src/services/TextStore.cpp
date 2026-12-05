#include "services/TextStore.h"

#include <fstream>
#include <sstream>

#include "core/ErrorState.h"
#include "services/ProfileSummary.h"

TextStore::TextStore(const FileManager& fileManager)
    : files(fileManager)
{
}

void TextStore::saveTextFile(const std::string& fileName, const std::string& text) const
{
    std::ofstream out(files.getTempFilePath(fileName));
    out << text;
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write " + fileName + ".");
        return;
    }
    files.replaceWithTempFile(fileName);
}

// ---------------------------------------------------------------------------
// config.txt
// ---------------------------------------------------------------------------

bool TextStore::loadConfig(AppConfig& config) const
{
    bool fileFound = files.fileExists("config.txt");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("config.txt"));
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open config.txt.");
        return false;
    }
    in >> config;   // AppConfig's own operator>> checks every line
    if (ErrorState::hasError())
    {
        return false;
    }
    return true;
}

void TextStore::saveConfig(const AppConfig& config) const
{
    std::ostringstream text;
    text << config;   // AppConfig's own operator<<
    saveTextFile("config.txt", text.str());
}

// ---------------------------------------------------------------------------
// users_index.txt  -  "username roll-number Id", one account per line
// ---------------------------------------------------------------------------

void TextStore::saveUsersIndex(const DynamicArray<Account*>& accounts) const
{
    std::ostringstream text;
    text << "# username roll-number id   (\"-\" = no roll number)\n";
    for (std::size_t i = 0; i < accounts.size(); i++)
    {
        std::string roll = accounts[i]->getRollNumberText();
        if (roll.empty())
        {
            roll = "-";
        }
        text << accounts[i]->getUsername() << " " << roll << " " << accounts[i]->getId() << "\n";
    }
    saveTextFile("users_index.txt", text.str());
}

// ---------------------------------------------------------------------------
// tags.txt  -  "#tag id id id", one tag per line
// ---------------------------------------------------------------------------

bool TextStore::loadTags(SortedMap<std::string, DynamicArray<int>>& tagIndex) const
{
    bool fileFound = files.fileExists("tags.txt");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("tags.txt"));
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open tags.txt.");
        return false;
    }

    tagIndex.clear();
    std::string line;
    while (std::getline(in, line))
    {
        if (line.empty())
        {
            continue;
        }
        std::istringstream words(line);
        std::string tag;
        words >> tag;
        if (tag.size() < 2 || tag[0] != '#')
        {
            ErrorState::report(ErrorState::FILE, "tags.txt: a line does not start with a #tag.");
            return false;
        }

        DynamicArray<int> postIds;
        std::string number;
        while (words >> number)
        {
            // Digit by digit (at most 9 digits, so the number always fits in an int).
            if (number.size() > 9)
            {
                ErrorState::report(ErrorState::FILE, "tags.txt: \"" + number + "\" is not a post Id.");
                return false;
            }
            int postId = 0;
            for (std::size_t i = 0; i < number.size(); i++)
            {
                if (number[i] < '0' || number[i] > '9')
                {
                    ErrorState::report(ErrorState::FILE, "tags.txt: \"" + number + "\" is not a post Id.");
                    return false;
                }
                postId = postId * 10 + (number[i] - '0');
            }
            postIds.push_back(postId);
        }
        tagIndex[tag.substr(1)] = postIds;
    }
    return true;
}

void TextStore::saveTags(const SortedMap<std::string, DynamicArray<int>>& tagIndex) const
{
    std::ostringstream text;
    for (std::size_t t = 0; t < tagIndex.size(); t++)   // tags in sorted order, as before
    {
        text << "#" << tagIndex.keyAt(t);
        const DynamicArray<int>& ids = tagIndex.valueAt(t);
        for (std::size_t i = 0; i < ids.size(); i++)
        {
            text << " " << ids[i];
        }
        text << "\n";
    }
    saveTextFile("tags.txt", text.str());
}

// ---------------------------------------------------------------------------
// activity.log
// ---------------------------------------------------------------------------

void TextStore::appendActivity(const InteractionEvent& event) const
{
    // std::ios::app = add to the end instead of replacing the file.
    std::ofstream out(files.getFilePath("activity.log"), std::ios::app);
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write activity.log.");
        return;
    }
    out << event << "\n";   // InteractionEvent's operator<< makes the line
}

DynamicArray<std::string> TextStore::readRecentActivity(int maxLines) const
{
    DynamicArray<std::string> allLines;
    std::ifstream in(files.getFilePath("activity.log"));
    std::string line;
    while (std::getline(in, line))
    {
        if (!line.empty())
        {
            allLines.push_back(line);
        }
    }

    // Newest (last) lines first.
    DynamicArray<std::string> recent;
    for (int i = static_cast<int>(allLines.size()) - 1; i >= 0; i--)
    {
        if (static_cast<int>(recent.size()) >= maxLines)
        {
            break;
        }
        recent.push_back(allLines[i]);
    }
    return recent;
}

// ---------------------------------------------------------------------------
// export_<name>.txt (D5)
// ---------------------------------------------------------------------------

std::string TextStore::exportProfile(const ProfileSummary& summary, const std::string& username) const
{
    std::ostringstream text;
    text << summary;   // ProfileSummary's own operator<<
    std::string fileName = "export_" + username + ".txt";
    saveTextFile(fileName, text.str());
    return fileName;
}
