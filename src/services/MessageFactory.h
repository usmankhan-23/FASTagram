#pragma once

#include <cstdint>

#include "models/Message.h"

// MessageFactory turns a type tag from messages.dat into an empty message of
// the right class (D1); the message then reads the rest of its record.
// The caller OWNS the returned object.
class MessageFactory
{
public:
    // Reports a file error (ErrorState) for an unknown tag.
    static Message* createEmpty(std::uint8_t typeTag);
};
