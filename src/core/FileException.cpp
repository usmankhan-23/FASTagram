#include "core/FileException.h"

// The ": std::runtime_error(message)" part calls the base class constructor.
// std::runtime_error stores the message, and what() returns it later.
FileException::FileException(const std::string& message)
    : std::runtime_error(message)
{
}
