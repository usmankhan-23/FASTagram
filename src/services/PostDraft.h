#pragma once

#include <string>
#include <vector>

// PostDraft collects what the New post screen (C1) has filled in, before a
// post exists. The PostFactory reads it and creates the right kind of post.
//
// It is a plain "bag of values" with public members on purpose: it has no
// rules of its own (the post classes check everything when they are built).
class PostDraft
{
public:
    enum Kind { PHOTO, TEXT, CAROUSEL, POLL, NOTICE, LOST_FOUND };

    PostDraft();

    Kind kind;
    int groupId;                          // -1 = a normal post
    std::string caption;                  // also: text post text, poll question, notice body, item details
    std::vector<std::string> imageNames;  // photo (1) or carousel (2-5)
    std::vector<std::string> pollOptions;
    std::string title;                    // notice title or lost-and-found item name
    std::string place;                    // lost-and-found place
    bool lost;                            // lost-and-found: lost (true) or found (false)
};
