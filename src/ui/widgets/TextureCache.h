#pragma once

#include <string>

#include "core/SortedMap.h"
#include "raylib.h"

// TextureCache owns every picture TEXTURE the UI draws (post pictures,
// avatars, chat photos). A texture is a picture copied into graphics memory,
// which raylib needs in order to draw it.
//
// Pictures are asked for by their ImageStore name (e.g. "art/library.png");
// the first request loads the file into a texture, later requests reuse it,
// so each picture is in graphics memory only once.
//
// Like Fonts, it is a class with only STATIC members: there is one cache for
// the whole UI, without a global variable. OWNERSHIP: the cache owns every
// texture it loaded and frees them all in unloadAll(), which the Application
// calls before closing the window.
class TextureCache
{
public:
    // The texture for an image name. Returns nullptr if the file is missing
    // or cannot be read (the caller then draws a simple placeholder). Use the
    // pointer straight away and do not keep it: loading another picture may
    // move the cached textures.
    static const Texture2D* get(const std::string& imageName);

    // Frees one texture (e.g. after its file was deleted) or all of them.
    static void forget(const std::string& imageName);
    static void unloadAll();

    // Draws a picture filling "area" (cropped to keep its shape). Draws a
    // grey placeholder if the picture cannot be loaded.
    static void drawPicture(const std::string& imageName, Rectangle area);

    // Draws a picture cut to a circle (avatars, highlight covers). Returns false
    // (and draws nothing) if the picture cannot be loaded.
    static bool drawCircle(const std::string& imageName, Vector2 centre, float radius);

    // The same for a texture that is NOT in the cache (e.g. a profile picture
    // previewed before it is saved). A picture that is not square uses its
    // centred square part.
    static bool drawTextureCircle(const Texture2D& texture, Vector2 centre, float radius);

private:
    static SortedMap<std::string, Texture2D> textures;
    static SortedMap<std::string, bool> failed;   // names that could not be loaded
};
