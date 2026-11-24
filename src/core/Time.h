#pragma once

#include <cstdint>

// Time is a small VALUE class: it stores one moment in time as the number
// of seconds since 1 January 1970 (the usual way computers count time).
// Every record (post, comment, message, ...) will store a Time.
//
// It is deliberately simple. Labels such as "2 min ago" or "Yesterday"
// belong to feature P7 and will be added in a later stage.
//
// OOP concepts:
// - ENCAPSULATION: the number of seconds is private; it can only be read
//   through getSeconds().
// - CONST MEMBER FUNCTIONS: functions marked "const" promise not to change
//   the object, so they can be used on read-only Time values.
// - OPERATOR OVERLOADING with NON-MEMBER FRIEND OPERATORS: two Times can be
//   compared (==, !=, <, >) and subtracted (later - earlier = seconds between
//   them). These operators are written outside the class and take both
//   Times as parameters, so "a < b" treats both sides the same way.
//   "friend" lets them read the private seconds value directly.
class Time
{
public:
    // Default constructor: the start point, 1 January 1970.
    Time();

    // Creates a Time from a stored number of seconds (used when loading).
    // "explicit" stops a plain number being turned into a Time by accident.
    explicit Time(std::int64_t secondsSince1970);

    // Returns the current time from the computer's clock.
    // STATIC: called as Time::now(), no object needed.
    static Time now();

    std::int64_t getSeconds() const;

    friend bool operator==(const Time& left, const Time& right);
    friend bool operator!=(const Time& left, const Time& right);
    friend bool operator<(const Time& left, const Time& right);
    friend bool operator>(const Time& left, const Time& right);

    // Number of seconds from "earlier" to "later".
    friend std::int64_t operator-(const Time& later, const Time& earlier);

private:
    std::int64_t seconds;
};
