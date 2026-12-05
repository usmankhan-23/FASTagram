#pragma once

#include <cstdint>

#include "models/Post.h"
#include "services/PostDraft.h"

// PostFactory is the ONE place that decides which Post class to create:
//   - C1: from a PostDraft filled in by the New post screen, so no screen
//     ever writes "new PhotoPost(...)" itself, and adding a post kind never
//     touches the screens;
//   - D1: from the one-byte type tag read from posts.dat (an empty object
//     that then reads itself).
// The caller OWNS the returned post (created with "new").
class PostFactory
{
public:
    // Reports a validation error (ErrorState) if the draft breaks a post's rules.
    static Post* createFromDraft(const PostDraft& draft, int authorId);

    // Reports a file error (ErrorState) for an unknown tag.
    static Post* createEmpty(std::uint8_t typeTag);
};
