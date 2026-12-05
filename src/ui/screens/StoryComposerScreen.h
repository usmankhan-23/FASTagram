#pragma once

#include <string>

#include "raylib.h"
#include "core/Picture.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"

// StoryComposerScreen - adds a story (feature S1).
//
// 1. "Browse computer..." opens the same NativeFilePicker as New post (or a
//    PNG/JPG is dropped on the window). The ImageStore reads and checks it.
// 2. The picture is previewed in the 9:16 story frame.
// 3. "Share to story" saves a private copy in images/stories and asks the
//    StoryManager to publish it (24 hours, S3). "Cancel" or the back arrow
//    leave nothing behind: nothing is written before Share, and if
//    publishing fails the saved copy is removed again.
//
// OWNERSHIP: the preview texture is graphics memory loaded by this screen
// and unloaded in its destructor (and before a new picture replaces it).
class StoryComposerScreen : public Screen
{
public:
    explicit StoryComposerScreen(ScreenManager& screenManager);
    ~StoryComposerScreen() override;

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void browse();
    void receiveFile(const std::string& path);
    void share();
    void dropPreview();
    Rectangle frameRect(Rectangle area) const;

    Picture picture;            // the chosen picture (deep copy, see Picture)
    bool hasPicture;
    Texture2D preview;          // OWNED
    bool hasPreview;

    Button browseButton;
    Button shareButton;
    Button cancelButton;
};
