#pragma once

#include "models/Post.h"

// P3: two to five pictures shown one at a time with arrows and dots.
//
// The post OWNS its list of picture names and pages through it with an
// overloaded operator[]:   carousel[0]  is the first picture's name.
// The screen never reaches into a raw vector; it asks the post.
class CarouselPost : public Post
{
public:
    static const int MIN_PICTURES = 2;
    static const int MAX_PICTURES = 5;

    CarouselPost(int authorId, int groupId, const std::string& caption,
                 const DynamicArray<std::string>& imageNames);
    CarouselPost();

    std::uint8_t getTypeTag() const override;
    std::string getKindName() const override;
    void paint(PostPainter& painter) const override;
    DynamicArray<std::string> getImageNames() const override;

    int getPageCount() const;

    // OPERATOR OVERLOADING: the name of picture number "index".
    // Throws std::out_of_range for an index outside 0 .. count-1.
    const std::string& operator[](int index) const;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    DynamicArray<std::string> pictures;
};
