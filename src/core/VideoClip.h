#pragma once

#include <istream>
#include <ostream>
#include <string>

// VideoClip (B1) is a small VALUE class: "this video file, this thumbnail
// picture, this long". A video post, a video story and a video message
// each hold one, the same way a photo post holds a picture name.
//
// Like pictures, the files themselves belong to the ImageStore; a clip only
// keeps their NAMES:
//   videoName      e.g. "posts/video_1764000000_3.mp4"  (in resources/videos)
//   thumbnailName  e.g. "posts/video_1764000000_4.png"  (in resources/images)
// The thumbnail is an ordinary picture, so every place that can show a
// picture (feed card, explore grid, chat bubble, story row) can show a
// video's thumbnail without knowing anything about video.
//
// Copying a VideoClip is fine: it only holds two names and a number.
class VideoClip
{
public:
    VideoClip();
    VideoClip(const std::string& videoName, const std::string& thumbnailName, int durationMilliseconds);

    bool isEmpty() const;                        // no video
    std::string getVideoName() const;
    std::string getThumbnailName() const;
    int getDurationMilliseconds() const;
    double getDurationSeconds() const;

    // "0:07", "1:05" - the label on a thumbnail.
    std::string getDurationLabel() const;
    // The same label for any number of seconds (also used by the player).
    static std::string formatSeconds(double seconds);

    bool usesFile(const std::string& fileName) const;   // the video or its thumbnail

    // Binary form inside a record (D1): two texts (length + characters) and
    // the length in milliseconds. A damaged length is reported (ErrorState).
    void write(std::ostream& out) const;
    void read(std::istream& in);

private:
    std::string videoName;
    std::string thumbnailName;
    int durationMilliseconds;
};
