#pragma once

#include <string>

#include "core/Picture.h"

// VideoReader - bonus item B1 (video posts, reels, video stories and video
// messages). It opens a video FILE (MP4, MOV, WMV, ...) and hands out its
// frames one after another as RGBA pixels, like a Picture.
//
// HOW: Windows itself can decode video through "Media Foundation" (part of
// every Windows 10/11 installation - nothing extra is installed or shipped).
// Only VideoReader.cpp talks to it. Just like NativeFilePicker, the Windows
// headers can never meet raylib.h, so this header uses only standard C++
// types and keeps the Windows objects behind plain void* pointers.
//
// SIZE: frames are scaled down so the longest side is at most
// MAX_FRAME_SIDE pixels - plenty for a 480 px wide window, and it keeps
// decoding and drawing fast.
//
// OWNERSHIP: the reader owns one frame buffer (new[]) and the Windows
// reader object; both are freed by close() and the destructor. Copying a
// VideoReader would share them, so copying is not allowed.
//
// Sound is not decoded: videos play silently (see README.txt).
class VideoReader
{
public:
    static const int MAX_FRAME_SIDE = 640;

    VideoReader();
    ~VideoReader();

    VideoReader(const VideoReader&) = delete;
    VideoReader& operator=(const VideoReader&) = delete;

    // Opens a video file. Returns false (and getProblem() says why) if the
    // file is missing, is not a video, or Windows cannot decode it.
    bool open(const std::string& path);
    void close();
    bool isOpen() const;

    // A short reason why open() or a read failed, for the user.
    std::string getProblem() const;

    int getWidth() const;              // of the frames handed out
    int getHeight() const;
    double getDurationSeconds() const;

    // Decodes the next frame into the reader's own buffer.
    // frameSeconds is the frame's place in the video. Returns false at the
    // end of the video (or if decoding fails).
    bool readNextFrame(double& frameSeconds);

    // The last decoded frame: width * height * 4 bytes (R, G, B, A), or
    // nullptr before the first frame. Owned by the reader.
    const unsigned char* getFrameBytes() const;

    // A copy of the last decoded frame (for a thumbnail).
    Picture copyFrame() const;

    // Jumps to a time; the next readNextFrame() gives the frame there (or
    // shortly before it - the decoder can only start at "key frames").
    bool seekTo(double seconds);

    // Convenience for importing: opens the file, reads the frame at about
    // a third of the way in (the first frames are often black), and fills
    // the thumbnail and duration. Returns false with "problem" filled.
    static bool readThumbnail(const std::string& path, Picture& thumbnail,
                              double& durationSeconds, std::string& problem);

private:
    bool chooseOutputFormat();     // asks for RGB frames at a small size
    bool readCurrentFormat();      // reads back the frame size and row stride

    void* sourceReader;            // IMFSourceReader* (owned, released in close())
    unsigned char* frame;          // OWNED: width * height * 4 bytes, or nullptr
    int width;
    int height;
    long rowStride;                // bytes per row in the decoder's buffer
    double durationSeconds;
    bool hasFrame;
    std::string problem;
};
