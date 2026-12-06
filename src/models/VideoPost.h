#pragma once

#include "core/VideoClip.h"
#include "models/Post.h"

// B1: a short video (at most ImageStore::MAX_VIDEO_SECONDS) with a caption.
// Video posts show in the feed like any post (their thumbnail with a play
// mark) and are also the REELS: the Reels screen plays them one after
// another, full height.
//
// Like a photo post, it keeps only NAMES (see VideoClip): the video file and
// its thumbnail picture belong to the ImageStore.
class VideoPost : public Post
{
public:
    VideoPost(int authorId, int groupId, const std::string& caption, const VideoClip& clip);
    VideoPost();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getKindName() const override;
    void paint(PostPainter& painter) const override;

    // The thumbnail AND the video: the ImageStore deletes both files when
    // the post is deleted and nothing else uses them.
    DynamicArray<std::string> getImageNames() const override;

    const VideoClip& getClip() const;
    const VideoClip* getVideo() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    VideoClip clip;
};
