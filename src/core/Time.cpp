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
// Feeds will use this to put the newest posts first.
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
