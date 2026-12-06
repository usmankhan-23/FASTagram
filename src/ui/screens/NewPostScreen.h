#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "core/PictureEditor.h"
#include "core/VideoClip.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Slider.h"
#include "ui/widgets/TextBox.h"
#include "ui/widgets/VideoPlayer.h"

// NewPostScreen (screen 04) is the third tab: create and publish a post.
//   - C1: choose the kind (Photo, Text, Carousel, Poll, Notice, Lost & Found).
//     The screen only fills a PostDraft; the PostFactory decides which Post
//     class to create, and the post classes check every rule. Notice is only
//     offered if the ACCOUNT says canPostNotice() (X2).
//   - C2: pick a picture from the app image folder, drag a PNG/JPG file
//     onto the window, or (bonus B10) "Browse computer..." with the Windows
//     Open dialog (NativeFilePicker). Dropped and browsed files go through
//     the SAME function, receivePictureFile(). The ImageStore reads it; on
//     Share the finished picture is saved (copied) into resources/images/posts.
//   - C3: a square crop (with zoom) is shown before posting. The
//     PictureEditor works on a DEEP COPY, so the original is never changed
//     and Cancel costs nothing.
//   - C4: Grayscale, Brightness, Contrast and Blur, each with its own
//     strength; they can be STACKED. Every filter is a functor object.
//   - B1 Video: "Choose video..." (or drag a video file onto the window).
//     The ImageStore checks and copies it straight away (videos are too big
//     to keep in memory) and the preview plays it. If the draft is never
//     shared - another video, Remove, or the screen closing - those files
//     are deleted again, so nothing unused stays behind.
//   - Share publishes and returns to Home with the feed refreshed.
//
// OWNERSHIP: the preview texture and the carousel thumbnail textures
// (graphics memory) belong to this screen; they are unloaded when replaced
// or removed and in the destructor.
//
// DRAFT PICTURES: a picture dropped (or browsed) into a carousel is kept IN MEMORY (a
// Picture) until Share. Only Share saves it into resources/images/posts, so
// removing it or leaving the draft never leaves an unused file behind.
class NewPostScreen : public Screen
{
public:
    explicit NewPostScreen(ScreenManager& screenManager);
    ~NewPostScreen() override;

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    // One chip per PostDraft::Kind, in the same order. ANONYMOUS has no chip
    // here (anonymous posts are written on the Anonymous board): see hasChip().
    static const int KIND_COUNT = 9;
    static const int FILTER_COUNT = 4;   // Grayscale, Brightness, Contrast, Blur
    static const int MAX_POLL_OPTIONS = 4;

    void selectKind(int newKind);
    static bool hasChip(int chipKind);
    void usePicture(const Picture& picture, const std::string& name);
    void addCarouselPicture(const std::string& imageName);     // from the app image folder
    void addDroppedCarouselPicture(const Picture& picture);    // a dropped/browsed file, kept in memory
    void removeLastCarouselPicture();
    void clearCarousel();
    void receiveDroppedFile();                          // C2: drag-and-drop
    void browseForPicture();                            // B10: the Windows Open dialog
    void receivePictureFile(const std::string& path);   // shared by both: one import path
    void setUpEditor(PictureEditor& target) const;   // C3 crop + C4 filters, chained calls
    void refreshPreview();               // C3 + C4: crop and filters on a small copy
    float layoutPictureSection(float x, float y, float width);
    float layoutPollSection(float x, float y, float width);
    float layoutLostFoundSection(float x, float y, float width);
    float layoutEventSection(float x, float y, float width);   // X3
    void browseForVideo();                              // B1: Windows Open dialog for videos
    void receiveVideoFile(const std::string& path);     // B1: shared by browse and drag-and-drop
    void discardDraftVideo();                           // B1: deletes the files of an unshared video
    float layoutVideoSection(float x, float y, float width);
    void share();
    void resetForm();
    void drawPictureSection() const;
    void drawValueRow(const std::string& name, const std::string& value, float x, float y, float width,
                      bool active) const;

    ScrollView scroll;
    Button kindChips[KIND_COUNT];
    int kind;                            // a PostDraft::Kind value

    // Photo: the editor (C3/C4) and its preview
    PictureEditor editor;                // works on a copy of the picked picture
    Picture previewSource;               // a small copy, so the preview is quick
    bool hasPicture;
    std::string pictureName;
    Texture2D previewTexture;            // OWNED (graphics memory)
    bool hasPreviewTexture;
    bool previewDirty;
    Slider zoomSlider;                   // C3 crop zoom
    Button filterChips[FILTER_COUNT];
    bool filterOn[FILTER_COUNT];
    float filterStrength[FILTER_COUNT];
    int selectedFilter;                  // whose strength the slider shows
    Slider strengthSlider;
    Rectangle previewArea;

    // Carousel: 2 to 5 pictures, in order. Entry i of each list belongs to
    // picture i:
    DynamicArray<std::string> carouselPictures;   // app image name, or "" for a dropped picture
    DynamicArray<Picture> carouselDropped;        // the dropped picture (empty for an app image)
    DynamicArray<Texture2D> carouselThumbnails;   // OWNED: thumbnail of a dropped picture (id 0 if none)
    Button removeLastButton;

    // Picture picker (the app image folder, C2)
    Button choosePictureButton;
    Button browseButton;                 // B10: "Browse computer..." (Windows Open dialog)
    Button cancelPictureButton;
    bool pickerOpen;
    DynamicArray<std::string> appImages;
    DynamicArray<Button> appImageButtons;
    float pickerY;

    TextBox captionBox;

    // Video (B1)
    VideoClip draftVideo;                // imported but not shared yet (empty = none)
    VideoPlayer videoPreview;            // OWNS its reader and texture (see VideoPlayer)
    Button chooseVideoButton;
    Button removeVideoButton;
    float videoHintY;

    // Text
    TextBox textBox;

    // Poll
    TextBox questionBox;
    TextBox optionBoxes[MAX_POLL_OPTIONS];
    int optionCount;
    Button addOptionButton;
    Button removeOptionButton;

    // Notice (feature X2)
    TextBox noticeTitleBox;
    TextBox noticeBodyBox;

    // Lost & Found
    Button lostFoundChips[2];
    int lostOrFound;          // 0 = Lost, 1 = Found
    TextBox itemBox;
    TextBox placeBox;

    // Event (feature X3)
    TextBox eventTitleBox;
    TextBox eventWhenBox;      // "2026-12-01 15:00"
    TextBox eventVenueBox;

    Button shareButton;

    // Positions for draw()
    float contentX;
    float kindTitleY;
    float sectionTitleY;
    float zoomLabelY;
    float filterTitleY;
    float strengthLabelY;
    float thumbnailsY;
};
