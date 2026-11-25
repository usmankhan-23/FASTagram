#pragma once

#include <stdexcept>
#include <string>

// ValidationException is thrown when someone tries to put a value into an
// object that breaks its rules - for example a password that is too short,
// an empty username or a roll number in the wrong format.
//
// The message is written for the person using the app (for example
// "Passwords need at least 6 characters."), so a screen can show it
// directly under the text box that caused it.
//
// INHERITANCE: like FileException it derives from std::runtime_error, which
// stores the message and returns it from what().
class ValidationException : public std::runtime_error
{
public:
    explicit ValidationException(const std::string& message);
};
