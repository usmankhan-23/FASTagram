#pragma once

#include <string>

#include "core/VideoClip.h"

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
    // B1: a video - its thumbnail with a play mark and the length.
    virtual void paintVideo(const VideoClip& clip) = 0;

    // I4: a shared post, known only by its Id. The painter looks the post up
    // and shows "Post unavailable" if it was deleted or may not be seen.
    virtual void paintSharedPost(int postId) = 0;

    // S4: a reply to a story. The painter shows the story's picture while
    // the story is still available, otherwise "Story unavailable".
    virtual void paintStoryReply(int storyId, int storyOwnerId, const std::string& storyImageName,
                                 const std::string& text) = 0;

    // M4: a message its sender unsent (any kind).
    virtual void paintUnsent() = 0;
};
