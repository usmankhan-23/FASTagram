#pragma once

#include <string>

// ImageUser is a tiny ABSTRACT INTERFACE for "anything that may be using a
// picture file". The PostManager (photo and carousel posts) and the
// ChatManager (photo messages) implement it.
//
// Before the ImageStore deletes a picture file, it asks every registered
// ImageUser; the file is deleted only if NOBODY uses it any more (handbook
// section 7: "its image file is deleted if nothing else uses it").
class ImageUser
{
public:
    virtual ~ImageUser() = default;
    virtual bool usesImage(const std::string& imageName) const = 0;
};
