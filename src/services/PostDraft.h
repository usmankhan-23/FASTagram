#pragma once

#include <string>
#include "core/DynamicArray.h"
#include "core/VideoClip.h"

// PostDraft collects what the New post screen (C1) has filled in, before a
// post exists. The PostFactory reads it and creates the right kind of post.
//
// It is a plain "bag of values" with public members on purpose: it has no
// rules of its own (the post classes check everything when they are built).
class PostDraft
{
public:
    enum Kind { PHOTO, TEXT, CAROUSEL, POLL, NOTICE, LOST_FOUND, EVENT, ANONYMOUS, VIDEO };

    PostDraft();

    Kind kind;
    int groupId;                          // -1 = a normal post
    std::string caption;                  // also: text post text, poll question, notice body, item/event details
    DynamicArray<std::string> imageNames;  // photo (1) or carousel (2-5)
    DynamicArray<std::string> pollOptions;
    std::string title;                    // notice title, lost-and-found item name or event title
    std::string place;                    // lost-and-found place or event venue
    std::string when;                     // X3: event date and time as typed, "2026-12-01 15:00"
    bool lost;                            // lost-and-found: lost (true) or found (false)
    int topic;                            // anonymous post: AnonymousPost::Topic
    VideoClip video;                      // B1 video post: the imported video
};
