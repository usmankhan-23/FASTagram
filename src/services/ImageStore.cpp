#include "services/ImageStore.h"

#include <filesystem>
#include <system_error>

#include "core/ErrorState.h"
#include "core/Time.h"
#include "raylib.h"
#include "services/VideoReader.h"

ImageStore::ImageStore()
    : savedCount(0)
{
}

ImageStore::~ImageStore()
{
    // The store owns every loaded picture.
    for (std::size_t i = 0; i < loaded.size(); i++)
    {
        delete loaded.valueAt(i);
    }
}

void ImageStore::addImageUser(const ImageUser* user)
{
    users.push_back(user);
}

std::string ImageStore::getFilePath(const std::string& imageName) const
{
    if (isVideoName(imageName))
    {
        return "videos/" + imageName;   // B1: video files have their own folder
    }
    return "images/" + imageName;
}

bool ImageStore::isVideoName(const std::string& name)
{
    std::size_t dot = name.rfind('.');
    if (dot == std::string::npos)
    {
        return false;
    }
    std::string extension = name.substr(dot);
    for (std::size_t i = 0; i < extension.size(); i++)
    {
        if (extension[i] >= 'A' && extension[i] <= 'Z')
        {
            extension[i] = static_cast<char>(extension[i] - 'A' + 'a');
        }
    }
    return extension == ".mp4" || extension == ".mov" || extension == ".m4v" ||
           extension == ".wmv" || extension == ".avi";
}

VideoClip ImageStore::importVideo(const std::string& sourcePath, const std::string& folder, int maxSeconds)
{
    if (!isVideoName(sourcePath))
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose an MP4, MOV, M4V, WMV or AVI video.");
        return VideoClip();
    }
    std::error_code error;
    std::uintmax_t bytes = std::filesystem::file_size(sourcePath, error);
    if (error)
    {
        ErrorState::report(ErrorState::VALIDATION, "The video file could not be found.");
        return VideoClip();
    }
    if (bytes > static_cast<std::uintmax_t>(MAX_VIDEO_BYTES))
    {
        ErrorState::report(ErrorState::VALIDATION, "Videos can be at most 50 MB.");
        return VideoClip();
    }

    // Can Windows play it? This also gives the length and the thumbnail.
    Picture thumbnail;
    double seconds = 0.0;
    std::string problem;
    if (!VideoReader::readThumbnail(sourcePath, thumbnail, seconds, problem))
    {
        ErrorState::report(ErrorState::VALIDATION, problem);
        return VideoClip();
    }
    if (seconds < 0.5)
    {
        ErrorState::report(ErrorState::VALIDATION, "This video is too short to share.");
        return VideoClip();
    }
    if (seconds > maxSeconds + 0.5)
    {
        ErrorState::report(ErrorState::VALIDATION, "Videos here can be at most " +
                           std::to_string(maxSeconds) + " seconds long.");
        return VideoClip();
    }

    // A new name in resources/videos/<folder>, keeping the extension.
    std::filesystem::create_directories("videos/" + folder, error);
    std::string extension = sourcePath.substr(sourcePath.rfind('.'));
    for (std::size_t i = 0; i < extension.size(); i++)
    {
        if (extension[i] >= 'A' && extension[i] <= 'Z')
        {
            extension[i] = static_cast<char>(extension[i] - 'A' + 'a');
        }
    }
    std::string videoName;
    do
    {
        savedCount++;
        videoName = folder + "/video_" + std::to_string(Time::now().getSeconds()) + "_" +
                    std::to_string(savedCount) + extension;
    } while (exists(videoName));

    std::filesystem::copy_file(sourcePath, getFilePath(videoName), error);
    if (error)
    {
        std::filesystem::remove(getFilePath(videoName), error);
        ErrorState::report(ErrorState::FILE, "Could not copy the video into FASTagram.");
        return VideoClip();
    }

    std::string thumbnailName = saveUserPicture(thumbnail, folder, "video_");
    if (thumbnailName.empty())
    {
        std::filesystem::remove(getFilePath(videoName), error);   // nothing half-imported stays
        return VideoClip();
    }
    return VideoClip(videoName, thumbnailName, static_cast<int>(seconds * 1000.0 + 0.5));
}

bool ImageStore::exists(const std::string& imageName) const
{
    std::error_code error;
    return !imageName.empty() && std::filesystem::exists(getFilePath(imageName), error);
}

DynamicArray<std::string> ImageStore::listAppImages() const
{
    DynamicArray<std::string> names;
    const char* folders[2] = { "art", "posts" };
    for (int f = 0; f < 2; f++)
    {
        std::error_code error;
        std::filesystem::directory_iterator files(std::string("images/") + folders[f], error);
        if (error)
        {
            continue;   // a missing folder simply has no pictures
        }
        std::filesystem::directory_iterator end;
        for (; files != end; files.increment(error))
        {
            if (error)
            {
                break;
            }
            std::string extension = files->path().extension().string();
            std::string fileName = files->path().filename().string();
            if (fileName.substr(0, 6) == "video_")
            {
                continue;   // B1: a video's thumbnail is not a picture to pick
            }
            if (extension == ".png" || extension == ".jpg" || extension == ".PNG" || extension == ".JPG")
            {
                names.push_back(std::string(folders[f]) + "/" + files->path().filename().string());
            }
        }
    }
    return names;
}

Picture ImageStore::readPictureFile(const std::string& path) const
{
    // raylib loads the file; we copy its pixels into our own Picture and
    // free raylib's copy straight away.
    Image image = LoadImage(path.c_str());
    if (image.data == nullptr)
    {
        return Picture();
    }
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Picture picture(image.width, image.height, static_cast<const unsigned char*>(image.data));
    UnloadImage(image);
    return picture.shrunkTo(MAX_SIDE);
}

const Picture& ImageStore::getPicture(const std::string& imageName)
{
    int found = loaded.indexOf(imageName);
    if (found != -1)
    {
        return *loaded.valueAt(static_cast<std::size_t>(found));
    }
    Picture* picture = new Picture(readPictureFile(getFilePath(imageName)));
    loaded[imageName] = picture;
    return *picture;
}

std::string ImageStore::savePostPicture(const Picture& picture)
{
    return saveUserPicture(picture, "posts", "photo_");
}

// Chat pictures get their own folder, so they never appear in the public
// picture lists (listAppImages() only lists "art" and "posts").
std::string ImageStore::saveChatPicture(const Picture& picture)
{
    return saveUserPicture(picture, "chat", "chat_");
}

std::string ImageStore::saveStoryPicture(const Picture& picture)
{
    return saveUserPicture(picture, "stories", "story_");
}

// Shared by savePostPicture() and saveChatPicture(): the same PNG, the same
// size limit and the same naming, only the folder and prefix differ.
std::string ImageStore::saveUserPicture(const Picture& picture, const std::string& folder,
                                        const std::string& prefix)
{
    if (picture.isEmpty())
    {
        ErrorState::report(ErrorState::FILE, "There is no picture to save.");
        return "";
    }

    std::error_code error;
    std::filesystem::create_directories("images/" + folder, error);

    // A name nobody has used: the current time plus a counter.
    std::string name;
    do
    {
        savedCount++;
        name = folder + "/" + prefix + std::to_string(Time::now().getSeconds()) + "_" +
               std::to_string(savedCount) + ".png";
    } while (exists(name));

    Picture small = picture.shrunkTo(SAVED_MAX_SIDE);

    // raylib's Image only BORROWS our bytes here to write the file.
    Image image;
    image.data = const_cast<unsigned char*>(small.getBytes());
    image.width = small.getWidth();
    image.height = small.getHeight();
    image.mipmaps = 1;
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    if (!ExportImage(image, getFilePath(name).c_str()))
    {
        ErrorState::report(ErrorState::FILE, "Could not save the picture " + name + ".");
        return "";
    }
    return name;
}

std::string ImageStore::saveAvatarPicture(const Picture& picture, int accountId)
{
    if (picture.isEmpty())
    {
        ErrorState::report(ErrorState::FILE, "There is no picture to save.");
        return "";
    }

    std::error_code error;
    std::filesystem::create_directories("images/avatars", error);

    // A name nobody has used: the account, the current time and a counter.
    // A NEW name for every change also means no old copy is ever shown from
    // a cache.
    std::string name;
    do
    {
        savedCount++;
        name = "avatars/user_" + std::to_string(accountId) + "_" + std::to_string(Time::now().getSeconds()) +
               "_" + std::to_string(savedCount) + ".png";
    } while (exists(name));

    // The biggest centred square, so a wide or tall picture is not squashed.
    Picture square = picture.cropSquare(1.0f, 0.0f, 0.0f);

    // raylib's Image only BORROWS our bytes. ImageResize replaces the pixel
    // memory of the image it changes, so it works on ImageCopy's own copy
    // (raylib's memory), never on our Picture's bytes.
    Image borrowed;
    borrowed.data = const_cast<unsigned char*>(square.getBytes());
    borrowed.width = square.getWidth();
    borrowed.height = square.getHeight();
    borrowed.mipmaps = 1;
    borrowed.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    Image avatar = ImageCopy(borrowed);
    ImageResize(&avatar, AVATAR_SIDE, AVATAR_SIDE);   // exactly 128 x 128, smaller or larger
    bool written = avatar.data != nullptr && ExportImage(avatar, getFilePath(name).c_str());
    UnloadImage(avatar);   // raylib's copy is ours to free
    if (!written)
    {
        ErrorState::report(ErrorState::FILE, "Could not save the picture " + name + ".");
        return "";
    }
    return name;
}

void ImageStore::deleteUploadedAvatar(const std::string& imageName)
{
    // Only pictures saved by saveAvatarPicture(), never the sample avatars.
    const std::string prefix = "avatars/user_";
    if (imageName.size() <= prefix.size() || imageName.substr(0, prefix.size()) != prefix)
    {
        return;
    }
    std::error_code error;
    std::filesystem::remove(getFilePath(imageName), error);

    int found = loaded.indexOf(imageName);
    if (found != -1)
    {
        delete loaded.valueAt(static_cast<std::size_t>(found));
        loaded.removeAt(static_cast<std::size_t>(found));
    }
}

void ImageStore::deleteIfUnused(const std::string& imageName)
{
    // Only pictures saved by users (published posts, chat pictures and
    // story pictures) may be deleted, never sample art.
    bool postPicture = imageName.size() > 6 && imageName.substr(0, 6) == "posts/";
    bool chatPicture = imageName.size() > 5 && imageName.substr(0, 5) == "chat/";
    bool storyPicture = imageName.size() > 8 && imageName.substr(0, 8) == "stories/";
    if (!postPicture && !chatPicture && !storyPicture)
    {
        return;
    }
    for (std::size_t i = 0; i < users.size(); i++)
    {
        if (users[i]->usesImage(imageName))
        {
            return;   // still in use somewhere
        }
    }

    std::error_code error;
    std::filesystem::remove(getFilePath(imageName), error);

    int found = loaded.indexOf(imageName);
    if (found != -1)
    {
        delete loaded.valueAt(static_cast<std::size_t>(found));
        loaded.removeAt(static_cast<std::size_t>(found));
    }
}
