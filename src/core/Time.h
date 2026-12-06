#pragma once

#include <cstdint>
#include <string>

// Time is a small VALUE class: it stores one moment in time as the number
// of seconds since 1 January 1970 (the usual way computers count time).
// Every record (post, comment, message, ...) stores a Time.
//
// Feature P7 (time labels): labelSince() turns a Time into a short text
// such as "5 min ago" or "Yesterday". Feature X8 (streaks) uses getDayNumber()
// to know on which calendar day something happened.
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
    static const std::int64_t SECONDS_PER_MINUTE = 60;
    static const std::int64_t SECONDS_PER_HOUR = 60 * 60;
    static const std::int64_t SECONDS_PER_DAY = 24 * 60 * 60;

    // Default constructor: the start point, 1 January 1970.
    Time();

    // Creates a Time from a stored number of seconds (used when loading).
    // "explicit" stops a plain number being turned into a Time by accident.
    explicit Time(std::int64_t secondsSince1970);

    // Returns the current time from the computer's clock.
    // STATIC: called as Time::now(), no object needed.
    static Time now();

    std::int64_t getSeconds() const;

    // A new Time that is "seconds" earlier, e.g. now().minus(3600) = one hour ago.
    Time minus(std::int64_t secondsEarlier) const;

    // Feature P7: a short label of how long ago this Time was, seen from "now".
    // "now" is a parameter (instead of reading the clock inside) so the
    // function is easy to test with fixed values.
    //   under 1 minute  -> "Just now"
    //   under 1 hour    -> "5 min ago"
    //   under 1 day     -> "3 h ago"
    //   the day before  -> "Yesterday"
    //   under 7 days    -> "4 days ago"
    //   older           -> the date, e.g. "12 Nov 2026"
    std::string labelSince(const Time& now) const;

    // The calendar day (in the computer's local time zone) as one number:
    // days since 1 January 1970. Two times on the same day give the same
    // number, and the next day gives the number + 1 (used for streaks, X8).
    int getDayNumber() const;

    // "12 Nov 2026" and "12 Nov 2026 14:05" (used by the log and the export).
    std::string toDateText() const;
    std::string toDateTimeText() const;

    // X3 (event posts): the text form people type, "2026-12-01 15:00"
    // (local time), and back. parseDateTime() checks every part (month
    // 1-12, a day that exists in that month, hour 0-23, minute 0-59) and
    // returns false for anything else, leaving "result" unchanged.
    std::string toInputText() const;
    static bool parseDateTime(const std::string& text, Time& result);

    friend bool operator==(const Time& left, const Time& right);
    friend bool operator!=(const Time& left, const Time& right);
    friend bool operator<(const Time& left, const Time& right);
    friend bool operator>(const Time& left, const Time& right);

    // Number of seconds from "earlier" to "later".
    friend std::int64_t operator-(const Time& later, const Time& earlier);

    // Splits the time into local year, month (1-12), day, hour and minute
    // (also used by the calendar badges of Campus Events).
    void toLocalParts(int& year, int& month, int& day, int& hour, int& minute) const;

private:

    std::int64_t seconds;
};
