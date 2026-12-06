#pragma once

#include <string>
#include "core/DynamicArray.h"
#include "core/VideoClip.h"

// PostPainter is the DRAWING CONTEXT that a post draws itself through
// (handbook section 4, "Where drawing code lives").
//
// Every kind of post has one virtual function, paint(PostPainter&), that
// tells the painter what its body is made of: "a picture", "a big text",
// "these poll options", ... The post only READS its own data and calls these
// functions; it never includes raylib or any ui header.
//
// The UI's PostCard implements this interface with real drawing. Because
// the post decides what to show (POLYMORPHISM), a feed can hold any mix of
// posts as Post* and draw them all in ONE loop, without asking which kind
// each one is.
//
// This is an ABSTRACT INTERFACE: only pure virtual functions.
class PostPainter
{
public:
    virtual ~PostPainter() = default;

    // The account looking at the post (a poll highlights this viewer's vote).
    virtual int getViewerId() const = 0;

    // A photo post: one square picture (imageName is relative to resources/images).
    virtual void showPicture(const std::string& imageName) = 0;

    // B1 a video post: its thumbnail with a play mark and the length.
    virtual void showVideo(const VideoClip& clip) = 0;

    // A carousel: several pictures with arrows and dots.
    virtual void showPictures(const DynamicArray<std::string>& imageNames) = 0;

    // A text post: the caption drawn large on a coloured card.
    virtual void showLargeText() = 0;

    // A poll: one call per option. myVote is the option this viewer chose (-1 = none).
    virtual void showPollOption(const std::string& text, int votes, bool isMyVote) = 0;

    // A notice (X2): a title above the text, with the "pinned" style.
    virtual void showNotice(const std::string& title) = 0;

    // A lost-and-found item (X4).
    virtual void showLostFound(const std::string& itemName, const std::string& place,
                               bool lost, bool claimed) = 0;

    // An event (X3): title, date and time, venue, the three answer counts,
    // this viewer's answer (-1 = none) and whether it has already started.
    virtual void showEvent(const std::string& title, const std::string& when, const std::string& venue,
                           int going, int maybe, int cannotGo, int myAnswer, bool started) = 0;
};
