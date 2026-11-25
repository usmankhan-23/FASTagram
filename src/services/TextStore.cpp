#include "services/TextStore.h"

#include <fstream>
#include <sstream>

#include "core/FileException.h"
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
        throw FileException("Could not write " + fileName + ".");
    }
    files.replaceWithTempFile(fileName);
}

// ---------------------------------------------------------------------------
// config.txt
// ---------------------------------------------------------------------------

bool TextStore::loadConfig(AppConfig& config) const
{
    if (!files.fileExists("config.txt"))
    {
        return false;
    }
    std::ifstream in(files.getFilePath("config.txt"));
    if (!in)
    {
        throw FileException("Could not open config.txt.");
    }
    in >> config;   // AppConfig's own operator>> checks every line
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

void TextStore::saveUsersIndex(const std::vector<Account*>& accounts) const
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

bool TextStore::loadTags(std::map<std::string, std::vector<int>>& tagIndex) const
{
    if (!files.fileExists("tags.txt"))
    {
        return false;
    }
    std::ifstream in(files.getFilePath("tags.txt"));
    if (!in)
    {
        throw FileException("Could not open tags.txt.");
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
            throw FileException("tags.txt: a line does not start with a #tag.");
        }

        std::vector<int> postIds;
        std::string number;
        while (words >> number)
        {
            for (std::size_t i = 0; i < number.size(); i++)
            {
                if (number[i] < '0' || number[i] > '9')
                {
                    throw FileException("tags.txt: \"" + number + "\" is not a post Id.");
                }
            }
            postIds.push_back(std::stoi(number));
        }
        tagIndex[tag.substr(1)] = postIds;
    }
    return true;
}

void TextStore::saveTags(const std::map<std::string, std::vector<int>>& tagIndex) const
{
    std::ostringstream text;
    std::map<std::string, std::vector<int>>::const_iterator item;
    for (item = tagIndex.begin(); item != tagIndex.end(); ++item)
    {
        text << "#" << item->first;
        for (std::size_t i = 0; i < item->second.size(); i++)
        {
            text << " " << item->second[i];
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
        throw FileException("Could not write activity.log.");
    }
    out << event << "\n";   // InteractionEvent's operator<< makes the line
}

std::vector<std::string> TextStore::readRecentActivity(int maxLines) const
{
    std::vector<std::string> allLines;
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
    std::vector<std::string> recent;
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
