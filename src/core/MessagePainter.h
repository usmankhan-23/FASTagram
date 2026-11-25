#pragma once

#include <string>

// MessagePainter is the DRAWING CONTEXT that a chat message draws itself
// through (feature M2: "each kind draws itself").
//
// Every kind of message has one virtual function, paint(MessagePainter&),
// that tells the painter what its bubble contains. The message only reads
// its own data; it never includes raylib or any ui header, so the models
// stay independent of the UI. The chat screen implements this interface
// with real drawing, and never asks which kind of message it holds.
//
// ABSTRACT INTERFACE: only pure virtual functions.
class MessagePainter
{
public:
    virtual ~MessagePainter() = default;

    virtual void paintText(const std::string& text) = 0;
    virtual void paintPicture(const std::string& imageName) = 0;
};
