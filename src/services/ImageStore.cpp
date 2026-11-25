#include "services/ImageStore.h"

#include <filesystem>
#include <system_error>

#include "core/FileException.h"
#include "core/Time.h"
#include "raylib.h"

ImageStore::ImageStore()
    : savedCount(0)
{
}

ImageStore::~ImageStore()
{
    // The store owns every loaded picture.
    std::map<std::string, Picture*>::iterator item;
    for (item = loaded.begin(); item != loaded.end(); ++item)
    {
        delete item->second;
    }
}

void ImageStore::addImageUser(const ImageUser* user)
{
    users.push_back(user);
}

std::string ImageStore::getFilePath(const std::string& imageName) const
{
    return "images/" + imageName;
}

bool ImageStore::exists(const std::string& imageName) const
{
    std::error_code error;
    return !imageName.empty() && std::filesystem::exists(getFilePath(imageName), error);
}

std::vector<std::string> ImageStore::listAppImages() const
{
    std::vector<std::string> names;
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
    std::map<std::string, Picture*>::iterator found = loaded.find(imageName);
    if (found != loaded.end())
    {
        return *found->second;
    }
    Picture* picture = new Picture(readPictureFile(getFilePath(imageName)));
    loaded[imageName] = picture;
    return *picture;
}

std::string ImageStore::savePostPicture(const Picture& picture)
{
    if (picture.isEmpty())
    {
        throw FileException("There is no picture to save.");
    }

    std::error_code error;
    std::filesystem::create_directories("images/posts", error);

    // A name nobody has used: the current time plus a counter.
    std::string name;
    do
    {
        savedCount++;
        name = "posts/photo_" + std::to_string(Time::now().getSeconds()) + "_" +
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
        throw FileException("Could not save the picture " + name + ".");
    }
    return name;
}

void ImageStore::deleteIfUnused(const std::string& imageName)
{
    // Only pictures published by users may be deleted, never sample art.
    if (imageName.size() < 6 || imageName.substr(0, 6) != "posts/")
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

    std::map<std::string, Picture*>::iterator found = loaded.find(imageName);
    if (found != loaded.end())
    {
        delete found->second;
        loaded.erase(found);
    }
}
