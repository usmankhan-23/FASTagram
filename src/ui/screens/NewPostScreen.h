#pragma once

#include <string>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Slider.h"
#include "ui/widgets/TextBox.h"

// NewPostScreen (screen 04) is the third tab: create and publish a post.
//   - Choose the kind (feature C1): Photo, Text, Carousel, Poll, Notice or
//     Lost & Found. Notice is only for Faculty, Society and Admin (X2).
//   - Pick a picture (C2): "Choose picture", or drag a PNG/JPG file onto the
//     window. A square crop preview is shown and Cancel removes it (C3).
//   - Filters (C4): Grayscale, Brightness, Contrast, Blur with a strength slider.
//   - Carousel: up to five pictures (P3). Poll: two to four options (P4).
//   - Text post with a character limit and counter (P2).
//   - Share publishes and returns to Home with the feed refreshed.
//
// Stage 2: the preview and filters are drawn on sample pictures and Share
// does not store anything yet. In Stage 3 a PostFactory creates the right
// Post class, the ImageStore copies the picture into the app, and the
// filters become functor classes that change real pixels.
class NewPostScreen : public Screen
{
public:
    explicit NewPostScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int KIND_COUNT = 6;
    static const int FILTER_COUNT = 5;

    void selectKind(int newKind);
    void selectFilter(int newFilter);
    void receiveDroppedFile();
    float layoutPictureSection(float x, float y, float width);
    float layoutPollSection(float x, float y, float width);
    float layoutLostFoundSection(float x, float y, float width);
    void share();
    void resetForm();
    void drawPictureSection() const;

    ScrollView scroll;
    Button kindChips[KIND_COUNT];
    int kind;                 // the same numbers as PostCard::Kind

    // Photo / carousel
    bool hasPicture;
    int pictureSeed;
    std::string pictureName;
    int carouselCount;
    Button choosePictureButton;
    Button cancelPictureButton;
    Button removeLastButton;
    Button filterChips[FILTER_COUNT];
    int filter;
    Slider strengthSlider;
    Rectangle previewArea;
    TextBox captionBox;

    // Text
    TextBox textBox;

    // Poll
    TextBox questionBox;
    TextBox optionBoxes[PostCard::MAX_POLL_OPTIONS];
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

    Button shareButton;

    // Positions for draw()
    float contentX;
    float kindTitleY;
    float sectionTitleY;
    float filterTitleY;
    float strengthLabelY;
    float thumbnailsY;
};
