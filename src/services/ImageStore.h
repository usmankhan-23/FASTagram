#pragma once

#include <string>
#include "core/DynamicArray.h"
#include "core/SortedMap.h"

#include "core/Picture.h"
#include "core/VideoClip.h"
#include "services/ImageUser.h"

// ImageStore is the ONE owner of every picture in the program (feature C2).
//
// Pictures are known by NAME, relative to resources/images, for example
//   "art/campus_library.png"   sample artwork (part of the project)
//   "posts/photo_1764000000_3.png"  a picture published by a user
// Posts and messages only store these names; they never hold pixels.
//
// OWNERSHIP: pictures loaded into memory are kept in "loaded" as Picture*
// created with "new"; the store hands them out by const reference and
// deletes them in its destructor. So there is exactly one buffer per
// picture - no duplicates. Copying the store is not allowed.
//
// VIDEOS (B1): the store also keeps the video FILES users upload, in
// resources/videos/<posts|stories|chat>. A video file has exactly the same
// life as a picture: it is known by name, used by posts, messages or
// stories, and deleted only when no ImageUser uses it any more - so it is
// kept by the same owner, and every existing "delete if unused" step works
// for videos too. A name ending in a video extension (".mp4", ...) is a
// video; getFilePath() sends it to the videos folder.
// Decoding the frames is NOT done here: that is the VideoReader's job.
//
// The store uses raylib only to read and write image FILES (PNG/JPG).
class ImageStore
{
public:
    static const int MAX_SIDE = 1080;          // handbook: longest side at most 1080 px
    static const int SAVED_MAX_SIDE = 720;     // published pictures (keeps files small)
    static const int AVATAR_SIDE = 128;        // handbook section 8: avatars are 128 x 128 PNG

    // B1 video limits: short videos only, so files stay small.
    static const int MAX_VIDEO_SECONDS = 60;          // video posts, reels and chat videos
    static const int MAX_STORY_VIDEO_SECONDS = 30;    // a story shows for at most 30 seconds
    static const long long MAX_VIDEO_BYTES = 50LL * 1024 * 1024;   // 50 MB

    ImageStore();
    ~ImageStore();

    ImageStore(const ImageStore&) = delete;
    ImageStore& operator=(const ImageStore&) = delete;

    // The PostManager and ChatManager register themselves (not owned).
    void addImageUser(const ImageUser* user);

    // Path to open the file with, e.g. "images/art/x.png", or for a video
    // "videos/posts/video_1.mp4" (the program runs inside the resources folder).
    std::string getFilePath(const std::string& imageName) const;
    bool exists(const std::string& imageName) const;

    // C2 "choose from the app image folder": every picture in images/art
    // and images/posts, as names.
    DynamicArray<std::string> listAppImages() const;

    // Loads a picture by name (once; later calls return the same buffer).
    // Returns an empty picture if the file is missing or not a picture.
    const Picture& getPicture(const std::string& imageName);

    // C2: reads a picture from ANY path (e.g. a file dragged onto the
    // window). Returns an empty picture if it cannot be read. Pictures larger
    // than MAX_SIDE are shrunk.
    Picture readPictureFile(const std::string& path) const;

    // Saves a finished picture into images/posts and returns its new name.
    // Reports a file error (ErrorState) if it cannot be written.
    std::string savePostPicture(const Picture& picture);
    // B10 in chat: saves a picture chosen from the computer for a photo
    // message, the same way as a post picture (PNG, at most SAVED_MAX_SIDE),
    // but in images/chat with a name such as "chat/chat_1764000000_1.png"
    // (returned). Chat pictures are private: listAppImages() does not list
    // them. Reports a file error (ErrorState) if it cannot be written.
    std::string saveChatPicture(const Picture& picture);

    // S1: saves a picture chosen for a story, the same way as a chat picture,
    // in images/stories with a name such as "stories/story_1764000000_1.png"
    // (returned). Story pictures are private: listAppImages() does not list
    // them. Reports a file error (ErrorState) if it cannot be written.
    std::string saveStoryPicture(const Picture& picture);

    // A4 + B10: saves a profile picture chosen from the computer. The picture
    // is cut to a centred square and resized to exactly AVATAR_SIDE x
    // AVATAR_SIDE, then saved as a PNG in images/avatars with a new name such
    // as "avatars/user_3_1764000000_1.png" (returned). Reports a file error (ErrorState)
    // if there is no picture or the file cannot be written.
    std::string saveAvatarPicture(const Picture& picture, int accountId);

    // Deletes a profile picture saved by saveAvatarPicture() (an
    // "avatars/user_..." name) once its account no longer uses it. The
    // generated sample avatars are never deleted.
    void deleteUploadedAvatar(const std::string& imageName);

    // B1: true if the name is a video file (by its extension).
    static bool isVideoName(const std::string& name);

    // B1: imports a video chosen from the computer for a post, story or chat
    // message (folder "posts", "stories" or "chat"). Checks it is a video
    // Windows can play, at most maxSeconds long and MAX_VIDEO_BYTES big,
    // copies the file into resources/videos/<folder> under a new name and
    // saves a thumbnail picture (in images/<folder>). Returns the clip; an
    // empty clip and a validation or file error (ErrorState) if refused.
    VideoClip importVideo(const std::string& sourcePath, const std::string& folder, int maxSeconds);

    // Deletes a user picture's (or video's) file if no ImageUser uses it any more.
    // Only "posts/", "chat/" and "stories/" pictures; sample artwork is never deleted.
    void deleteIfUnused(const std::string& imageName);

private:
    // Saves into images/<folder> as "<folder>/<prefix><time>_<n>.png".
    std::string saveUserPicture(const Picture& picture, const std::string& folder,
                                const std::string& prefix);

    SortedMap<std::string, Picture*> loaded;
    DynamicArray<const ImageUser*> users;
    int savedCount;
};
