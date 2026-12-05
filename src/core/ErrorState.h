#pragma once

#include <string>

// ErrorState remembers the ONE error that is waiting to be handled, instead
// of throwing an exception (exception handling is not used in this project).
//
// HOW IT IS USED:
//   - The function that finds a problem calls report() with a kind and a
//     clear message, and then RETURNS at once (nothing else is changed).
//   - Each function that called it checks hasError() straight after the
//     call and, if it is set, returns as well. The error travels back up
//     the calls step by step.
//   - The one place that deals with it (for example a screen that shows a
//     toast, or the startup check) reads getMessage() and calls clear().
//
// Two kinds are kept apart, because they are handled in different places:
//   VALIDATION - a rule of a class was broken (an empty name, a short
//                password, ...); a screen shows the message to the user.
//   FILE       - a data file is missing, damaged or cannot be written; the
//                startup check (D3) or a toast shows the message.
//
// Every report is also printed with cout (on the console in Debug builds).
//
// The class has only STATIC members: there is one error state for the whole
// program, without a global variable (like Theme and Fonts).
class ErrorState
{
public:
    enum Kind
    {
        NONE,
        VALIDATION,
        FILE
    };

    // Records an error. If one is already waiting, the FIRST one is kept
    // (just as the first exception used to stop everything after it).
    static void report(Kind errorKind, const std::string& errorMessage);

    static bool hasError();
    static bool hasValidationError();
    static bool hasFileError();
    static Kind getKind();
    static const std::string& getMessage();

    // The error has been dealt with.
    static void clear();

private:
    static Kind kind;
    static std::string message;
};
