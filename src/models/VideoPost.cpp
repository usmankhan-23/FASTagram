#include "models/VideoPost.h"

#include "core/ErrorState.h"

VideoPost::VideoPost(int authorId, int groupId, const std::string& caption, const VideoClip& videoClip)
    : Post(authorId, groupId, caption),
      clip(videoClip)
{
    if (videoClip.isEmpty() || videoClip.getThumbnailName().empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a video first.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a check failed: no Id is used up
    }
    takeNextId();   // all checks passed
}

VideoPost::VideoPost()
    : Post()
{
}

std::uint8_t VideoPost::getTypeTag() const
{
    return TAG_VIDEO;
}

std::string VideoPost::getKindName() const
{
    return "Video";
}

void VideoPost::paint(PostPainter& painter) const
{
    painter.showVideo(clip);
}

DynamicArray<std::string> VideoPost::getImageNames() const
{
    // The thumbnail FIRST: places that show "the post's picture" take [0].
    DynamicArray<std::string> names;
    names.push_back(clip.getThumbnailName());
    names.push_back(clip.getVideoName());
    return names;
}

const VideoClip& VideoPost::getClip() const
{
    return clip;
}

const VideoClip* VideoPost::getVideo() const
{
    return &clip;
}

void VideoPost::write(std::ostream& out) const
{
    Post::write(out);
    clip.write(out);
}

void VideoPost::read(std::istream& in)
{
    Post::read(in);
    clip.read(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (clip.isEmpty())
    {
        ErrorState::report(ErrorState::FILE, "posts.dat: a video post has no video.");
    }
}
