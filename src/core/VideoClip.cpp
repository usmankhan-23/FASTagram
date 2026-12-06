#include "core/VideoClip.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

// A stored length above this (one hour) can only come from a damaged file.
static const int MAX_STORED_MILLISECONDS = 3600 * 1000;

VideoClip::VideoClip()
    : durationMilliseconds(0)
{
}

VideoClip::VideoClip(const std::string& video, const std::string& thumbnail, int milliseconds)
    : videoName(video),
      thumbnailName(thumbnail),
      durationMilliseconds(milliseconds < 0 ? 0 : milliseconds)
{
}

bool VideoClip::isEmpty() const
{
    return videoName.empty();
}

std::string VideoClip::getVideoName() const
{
    return videoName;
}

std::string VideoClip::getThumbnailName() const
{
    return thumbnailName;
}

int VideoClip::getDurationMilliseconds() const
{
    return durationMilliseconds;
}

double VideoClip::getDurationSeconds() const
{
    return durationMilliseconds / 1000.0;
}

std::string VideoClip::getDurationLabel() const
{
    return formatSeconds(getDurationSeconds());
}

std::string VideoClip::formatSeconds(double seconds)
{
    int whole = seconds < 0.0 ? 0 : static_cast<int>(seconds + 0.5);
    int minutes = whole / 60;
    int rest = whole % 60;
    return std::to_string(minutes) + ":" + (rest < 10 ? "0" : "") + std::to_string(rest);
}

bool VideoClip::usesFile(const std::string& fileName) const
{
    return !fileName.empty() && (fileName == videoName || fileName == thumbnailName);
}

void VideoClip::write(std::ostream& out) const
{
    BinaryIO::writeString(out, videoName);
    BinaryIO::writeString(out, thumbnailName);
    BinaryIO::writeInt32(out, durationMilliseconds);
}

void VideoClip::read(std::istream& in)
{
    videoName = BinaryIO::readString(in);
    thumbnailName = BinaryIO::readString(in);
    durationMilliseconds = BinaryIO::readInt32(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (durationMilliseconds < 0 || durationMilliseconds > MAX_STORED_MILLISECONDS)
    {
        ErrorState::report(ErrorState::FILE, "A video's length in the data files is damaged.");
    }
}
