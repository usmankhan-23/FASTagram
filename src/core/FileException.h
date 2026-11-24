#pragma once

#include <stdexcept>
#include <string>

// FileException is thrown whenever a data file cannot be used:
// the file is missing, too short, has a wrong header, or could not be saved.
//
// OOP concept - INHERITANCE:
// It derives from std::runtime_error (a standard C++ exception class),
// so it automatically gets a what() function that returns the error message.
// Code can catch it either as a FileException or as any std::exception.
class FileException : public std::runtime_error
{
public:
    // The constructor passes the message up to the base class.
    // This is called "constructor chaining": the base part is built first.
    explicit FileException(const std::string& message);
};
