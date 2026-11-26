#include "core/AppConfig.h"

#include "core/FileException.h"

AppConfig::AppConfig()
    : darkMode(false),
      windowWidth(480),
      windowHeight(820),
      usageLimitMinutes(0)
{
}

bool AppConfig::isDarkMode() const
{
    return darkMode;
}

void AppConfig::setDarkMode(bool dark)
{
    darkMode = dark;
}

int AppConfig::getWindowWidth() const
{
    return windowWidth;
}

int AppConfig::getWindowHeight() const
{
    return windowHeight;
}

void AppConfig::setWindowSize(int width, int height)
{
    // The handbook's minimum window size is 360 x 640.
    if (width < 360)
    {
        width = 360;
    }
    if (height < 640)
    {
        height = 640;
    }
    windowWidth = width;
    windowHeight = height;
}

int AppConfig::getUsageLimitMinutes() const
{
    return usageLimitMinutes;
}

void AppConfig::setUsageLimitMinutes(int minutes)
{
    if (minutes < 0)
    {
        minutes = 0;   // 0 = no reminder
    }
    usageLimitMinutes = minutes;
}

int AppConfig::getNextId(const std::string& kind) const
{
    // map::find returns end() if the key is not in the map.
    std::map<std::string, int>::const_iterator found = nextIds.find(kind);
    if (found == nextIds.end())
    {
        return 1;
    }
    return found->second;
}

void AppConfig::setNextId(const std::string& kind, int nextId)
{
    nextIds[kind] = nextId;
}

int AppConfig::toNumber(const std::string& name, const std::string& text)
{
    if (text.empty() || text.size() > 9)
    {
        throw FileException("config.txt: \"" + name + "\" needs a number.");
    }
    int number = 0;
    for (std::size_t i = 0; i < text.size(); i++)
    {
        if (text[i] < '0' || text[i] > '9')
        {
            throw FileException("config.txt: \"" + name + "\" needs a number, not \"" + text + "\".");
        }
        number = number * 10 + (text[i] - '0');
    }
    return number;
}

std::ostream& operator<<(std::ostream& out, const AppConfig& config)
{
    out << "# FASTagram settings. One name=value per line; you may edit the values.\n";
    if (config.darkMode)
    {
        out << "theme=dark\n";
    }
    else
    {
        out << "theme=light\n";
    }
    out << "window_width=" << config.windowWidth << "\n";
    out << "window_height=" << config.windowHeight << "\n";
    out << "usage_limit_minutes=" << config.usageLimitMinutes << "\n";

    std::map<std::string, int>::const_iterator item;
    for (item = config.nextIds.begin(); item != config.nextIds.end(); ++item)
    {
        out << "next_" << item->first << "_id=" << item->second << "\n";
    }
    return out;
}

std::istream& operator>>(std::istream& in, AppConfig& config)
{
    std::string line;
    while (std::getline(in, line))
    {
        // Remove a Windows '\r' at the end, skip empty lines and comments.
        if (!line.empty() && line[line.size() - 1] == '\r')
        {
            line.erase(line.size() - 1);
        }
        if (line.empty() || line[0] == '#')
        {
            continue;
        }

        std::size_t equals = line.find('=');
        if (equals == std::string::npos)
        {
            throw FileException("config.txt: the line \"" + line + "\" has no '='.");
        }
        std::string name = line.substr(0, equals);
        std::string value = line.substr(equals + 1);

        if (name == "theme")
        {
            if (value != "light" && value != "dark")
            {
                throw FileException("config.txt: theme must be light or dark.");
            }
            config.darkMode = value == "dark";
        }
        else if (name == "window_width")
        {
            config.setWindowSize(AppConfig::toNumber(name, value), config.windowHeight);
        }
        else if (name == "window_height")
        {
            config.setWindowSize(config.windowWidth, AppConfig::toNumber(name, value));
        }
        else if (name == "usage_limit_minutes")
        {
            config.usageLimitMinutes = AppConfig::toNumber(name, value);
        }
        else if (name.size() > 8 && name.substr(0, 5) == "next_" && name.substr(name.size() - 3) == "_id")
        {
            // "next_post_id" -> kind "post"
            std::string kind = name.substr(5, name.size() - 8);
            config.nextIds[kind] = AppConfig::toNumber(name, value);
        }
        // Unknown names are ignored, so an older program can read a newer file.
    }
    return in;
}
