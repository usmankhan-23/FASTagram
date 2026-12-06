#pragma once

#include <istream>
#include <ostream>
#include <string>

#include "core/Time.h"
#include "core/VideoClip.h"

// HighlightItem is ONE story kept in a highlight (feature R5).
//
// It is a SNAPSHOT, not a pointer: when a story is added to a highlight,
// the story's Id, picture name and creation time are copied in here. The
// story itself can then expire after 24 hours and be deleted from
// stories.dat, while the highlight still has everything it needs. The
// picture FILE is not copied: the highlight uses the same ImageStore name,
// and the ImageStore keeps the file while any story or highlight uses it.
//
// A small VALUE class (copyable): it holds only an int, a string and a Time.
class HighlightItem
{
public:
    HighlightItem();
    HighlightItem(int storyId, const std::string& imageName, const Time& createdAt);
    // B1: a video story's snapshot also keeps the video (by name).
    HighlightItem(int storyId, const std::string& imageName, const Time& createdAt, const VideoClip& video);

    int getStoryId() const;
    std::string getImageName() const;
    Time getCreatedAt() const;
    const VideoClip& getVideo() const;   // empty for a picture story
    bool usesFile(const std::string& fileName) const;

    // Written inside the Highlight's record. readFrom() reports a file
    // error (ErrorState) for a damaged item.
    void writeTo(std::ostream& out) const;
    void readFrom(std::istream& in);

private:
    int storyId;
    std::string imageName;
    Time createdAt;
    VideoClip video;
};
