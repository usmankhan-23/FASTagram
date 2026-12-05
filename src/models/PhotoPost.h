#pragma once

#include "models/Post.h"

// P1: one square picture with a caption. The picture itself lives in a file
// owned by the ImageStore; the post only keeps its NAME, e.g.
// "posts/photo_12.png" (relative to resources/images).
class PhotoPost : public Post
{
public:
    PhotoPost(int authorId, int groupId, const std::string& caption, const std::string& imageName);
    PhotoPost();

    std::uint8_t getTypeTag() const override;
    std::string getKindName() const override;
    void paint(PostPainter& painter) const override;
    DynamicArray<std::string> getImageNames() const override;

    std::string getImageName() const;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string imageName;
};
