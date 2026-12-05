#include "core/ErrorState.h"

#include <iostream>

ErrorState::Kind ErrorState::kind = ErrorState::NONE;
std::string ErrorState::message = "";

void ErrorState::report(Kind errorKind, const std::string& errorMessage)
{
    if (kind != NONE)
    {
        return;   // an earlier error is still waiting: keep that one
    }
    kind = errorKind;
    message = errorMessage;
    if (errorKind == FILE)
    {
        std::cout << "[FASTagram] File error: " << errorMessage << std::endl;
    }
    else
    {
        std::cout << "[FASTagram] " << errorMessage << std::endl;
    }
}

bool ErrorState::hasError()
{
    return kind != NONE;
}

bool ErrorState::hasValidationError()
{
    return kind == VALIDATION;
}

bool ErrorState::hasFileError()
{
    return kind == FILE;
}

ErrorState::Kind ErrorState::getKind()
{
    return kind;
}

const std::string& ErrorState::getMessage()
{
    return message;
}

void ErrorState::clear()
{
    kind = NONE;
    message = "";
}
