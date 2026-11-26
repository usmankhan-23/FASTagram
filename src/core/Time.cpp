#include "core/Time.h"

#include <ctime>

Time::Time()
    : seconds(0)
{
}

Time::Time(std::int64_t secondsSince1970)
    : seconds(secondsSince1970)
{
}

// std::time(nullptr) asks the operating system for the current time,
// already counted in seconds since 1 January 1970.
Time Time::now()
{
    std::time_t currentTime = std::time(nullptr);
    return Time(static_cast<std::int64_t>(currentTime));
}

std::int64_t Time::getSeconds() const
{
    return seconds;
}

Time Time::minus(std::int64_t secondsEarlier) const
{
    return Time(seconds - secondsEarlier);
}

std::string Time::labelSince(const Time& now) const
{
    std::int64_t secondsAgo = now - *this;   // uses our own operator-
    if (secondsAgo < 0)
    {
        secondsAgo = 0;   // a clock set slightly wrong should not show "-5 min"
    }

    if (secondsAgo < SECONDS_PER_MINUTE)
    {
        return "Just now";
    }
    if (secondsAgo < SECONDS_PER_HOUR)
    {
        return std::to_string(secondsAgo / SECONDS_PER_MINUTE) + " min ago";
    }
    if (secondsAgo < SECONDS_PER_DAY)
    {
        return std::to_string(secondsAgo / SECONDS_PER_HOUR) + " h ago";
    }

    int daysAgo = now.getDayNumber() - getDayNumber();
    if (daysAgo <= 1)
    {
        return "Yesterday";
    }
    if (daysAgo < 7)
    {
        return std::to_string(daysAgo) + " days ago";
    }
    return toDateText();
}

void Time::toLocalParts(int& year, int& month, int& day, int& hour, int& minute) const
{
    std::time_t value = static_cast<std::time_t>(seconds);
    std::tm parts = {};
    // localtime_s is the safe Windows version of std::localtime: it fills
    // our own "parts" variable instead of a shared hidden one.
    localtime_s(&parts, &value);
    year = parts.tm_year + 1900;
    month = parts.tm_mon + 1;
    day = parts.tm_mday;
    hour = parts.tm_hour;
    minute = parts.tm_min;
}

int Time::getDayNumber() const
{
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    toLocalParts(year, month, day, hour, minute);

    // Count the days from 1 January 1970 to this local date.
    // Step 1: whole years. Step 2: whole months of this year. Step 3: days.
    int days = 0;
    for (int y = 1970; y < year; y++)
    {
        bool leapYear = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
        if (leapYear)
        {
            days += 366;
        }
        else
        {
            days += 365;
        }
    }

    int daysInMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool thisYearLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (thisYearLeap)
    {
        daysInMonth[1] = 29;
    }
    for (int m = 1; m < month; m++)
    {
        days += daysInMonth[m - 1];
    }

    days += day - 1;
    return days;
}

std::string Time::toDateText() const
{
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    toLocalParts(year, month, day, hour, minute);

    const char* monthNames[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    return std::to_string(day) + " " + monthNames[month - 1] + " " + std::to_string(year);
}

std::string Time::toDateTimeText() const
{
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    toLocalParts(year, month, day, hour, minute);

    std::string hourText = std::to_string(hour);
    std::string minuteText = std::to_string(minute);
    if (hour < 10)
    {
        hourText = "0" + hourText;
    }
    if (minute < 10)
    {
        minuteText = "0" + minuteText;
    }
    return toDateText() + " " + hourText + ":" + minuteText;
}

std::string Time::toInputText() const
{
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    toLocalParts(year, month, day, hour, minute);
    int parts[4] = { month, day, hour, minute };
    std::string twoDigits[4];
    for (int i = 0; i < 4; i++)
    {
        twoDigits[i] = std::to_string(parts[i]);
        if (parts[i] < 10)
        {
            twoDigits[i] = "0" + twoDigits[i];
        }
    }
    return std::to_string(year) + "-" + twoDigits[0] + "-" + twoDigits[1] + " " + twoDigits[2] + ":" +
           twoDigits[3];
}

// Reads the digits text[start] .. text[start + count - 1] as a number,
// or returns -1 if one of them is not a digit.
static int readDigits(const std::string& text, std::size_t start, std::size_t count)
{
    int value = 0;
    for (std::size_t i = start; i < start + count; i++)
    {
        if (text[i] < '0' || text[i] > '9')
        {
            return -1;
        }
        value = value * 10 + (text[i] - '0');
    }
    return value;
}

bool Time::parseDateTime(const std::string& text, Time& result)
{
    // Exactly "YYYY-MM-DD HH:MM": 16 characters with the separators in place.
    if (text.size() != 16 || text[4] != '-' || text[7] != '-' || text[10] != ' ' || text[13] != ':')
    {
        return false;
    }
    int year = readDigits(text, 0, 4);
    int month = readDigits(text, 5, 2);
    int day = readDigits(text, 8, 2);
    int hour = readDigits(text, 11, 2);
    int minute = readDigits(text, 14, 2);
    if (year < 1970 || year > 2100 || month < 1 || month > 12 || day < 1 || hour < 0 || hour > 23 ||
        minute < 0 || minute > 59)
    {
        return false;
    }
    // The days of each month; February has 29 in a leap year.
    int daysInMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool leapYear = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    if (leapYear)
    {
        daysInMonth[1] = 29;
    }
    if (day > daysInMonth[month - 1])
    {
        return false;   // e.g. 31 April or 29 February 2027
    }

    // mktime turns local date parts into seconds since 1970.
    std::tm parts = {};
    parts.tm_year = year - 1900;
    parts.tm_mon = month - 1;
    parts.tm_mday = day;
    parts.tm_hour = hour;
    parts.tm_min = minute;
    parts.tm_isdst = -1;   // let the system decide about summer time
    std::time_t value = std::mktime(&parts);
    if (value == static_cast<std::time_t>(-1))
    {
        return false;
    }
    result = Time(static_cast<std::int64_t>(value));
    return true;
}

// ---------------------------------------------------------------------------
// Non-member friend operators.
// They are not inside the class, but "friend" (declared in Time.h)
// allows them to read the private "seconds" member.
// ---------------------------------------------------------------------------

bool operator==(const Time& left, const Time& right)
{
    return left.seconds == right.seconds;
}

bool operator!=(const Time& left, const Time& right)
{
    return left.seconds != right.seconds;
}

// An earlier time is "less than" a later time.
bool operator<(const Time& left, const Time& right)
{
    return left.seconds < right.seconds;
}

bool operator>(const Time& left, const Time& right)
{
    return left.seconds > right.seconds;
}

// Example: Time::now() - postTime gives how many seconds ago a post was made.
std::int64_t operator-(const Time& later, const Time& earlier)
{
    return later.seconds - earlier.seconds;
}
