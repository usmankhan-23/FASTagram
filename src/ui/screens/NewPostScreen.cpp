#include "ui/screens/NewPostScreen.h"

#include "core/BlurFilter.h"
#include "core/BrightnessFilter.h"
#include "core/ContrastFilter.h"
#include "core/ErrorState.h"
#include "core/GrayscaleFilter.h"
#include "core/Theme.h"
#include "models/CarouselPost.h"
#include "models/EventPost.h"
#include "models/LostFoundPost.h"
#include "models/NoticePost.h"
#include "models/PollPost.h"
#include "models/TextPost.h"
#include "services/ImageStore.h"
#include "services/PostDraft.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/NativeFilePicker.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float FIELD_HEIGHT = 46.0f;
static const float FIELD_GAP = 28.0f;      // includes room for an error line
static const float MAX_PREVIEW_SIZE = 320.0f;
static const int PREVIEW_PIXELS = 320;     // the preview is worked out on a small copy
static const float THUMBNAIL_SIZE = 56.0f;
static const int MAX_APP_IMAGES = 12;
static const int THUMBNAIL_PIXELS = 128;   // dropped carousel pictures are shown from a small copy

// Copies a Picture's pixels into graphics memory. raylib's Image only
// BORROWS our bytes here; LoadTextureFromImage makes its own copy.
static Texture2D makeTexture(const Picture& picture)
{
    Image image;
    image.data = const_cast<unsigned char*>(picture.getBytes());
    image.width = picture.getWidth();
    image.height = picture.getHeight();
    image.mipmaps = 1;
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    Texture2D texture = LoadTextureFromImage(image);
    SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    return texture;
}

NewPostScreen::NewPostScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      kind(PostDraft::PHOTO),
      hasPicture(false),
      pictureName(""),
      hasPreviewTexture(false),
      previewDirty(false),
      selectedFilter(0),
      previewArea({ 0, 0, 0, 0 }),
      removeLastButton("Remove last", Button::SECONDARY),
      choosePictureButton("Choose picture", Button::SECONDARY),
      browseButton("Browse computer...", Button::SECONDARY),
      cancelPictureButton("Cancel", Button::SECONDARY),
      pickerOpen(false),
      pickerY(0.0f),
      captionBox("Write a caption..."),
      chooseVideoButton("Choose video...", Button::SECONDARY),
      removeVideoButton("Remove video", Button::SECONDARY),
      videoHintY(0.0f),
      textBox("What's on your mind?"),
      questionBox("Ask a question"),
      optionCount(2),
      addOptionButton("Add option", Button::TEXT),
      removeOptionButton("Remove option", Button::TEXT),
      noticeTitleBox("Notice title (e.g. Mid-terms start Monday)"),
      noticeBodyBox("Details for everyone on campus"),
      lostOrFound(0),
      itemBox("What is it? (e.g. Blue water bottle)"),
      placeBox("Where? (e.g. Library, 2nd floor)"),
      eventTitleBox("Event title (e.g. Robotics workshop)"),
      eventWhenBox("Date and time, e.g. 2026-12-01 15:00"),
      eventVenueBox("Venue (e.g. Lab 3)"),
      shareButton("Share", Button::PRIMARY),
      contentX(0.0f), kindTitleY(0.0f), sectionTitleY(0.0f), zoomLabelY(0.0f), filterTitleY(0.0f),
      strengthLabelY(0.0f), thumbnailsY(0.0f)
{
    previewTexture = Texture2D{ 0, 0, 0, 0, 0 };

    // Index = PostDraft::Kind. ANONYMOUS ("") has no chip on this screen.
    const char* kindNames[KIND_COUNT] = { "Photo", "Text", "Carousel", "Poll", "Notice", "Lost & Found", "Event",
                                          "", "Video" };
    for (int i = 0; i < KIND_COUNT; i++)
    {
        kindChips[i] = Button(kindNames[i], Button::CHIP);
    }
    kindChips[PostDraft::NOTICE].setTooltip("Only Faculty, Society and Admin accounts can post notices");
    kindChips[PostDraft::VIDEO].setTooltip("A short video (up to 60 seconds); it also shows in Reels");

    const char* filterNames[FILTER_COUNT] = { "Grayscale", "Brightness", "Contrast", "Blur" };
    for (int i = 0; i < FILTER_COUNT; i++)
    {
        filterChips[i] = Button(filterNames[i], Button::CHIP);
        filterChips[i].setTooltip("Click to add or remove; filters can be stacked");
        filterOn[i] = false;
        filterStrength[i] = 0.6f;
    }

    lostFoundChips[0] = Button("Lost", Button::CHIP);
    lostFoundChips[1] = Button("Found", Button::CHIP);
    lostFoundChips[0].setSelected(true);

    captionBox.setMaxLength(Post::MAX_CAPTION_LENGTH);
    captionBox.setShowCounter(true);
    textBox.setMaxLength(TextPost::MAX_TEXT_LENGTH);   // a text post has a character limit (P2)
    textBox.setShowCounter(true);
    questionBox.setMaxLength(120);
    for (int i = 0; i < MAX_POLL_OPTIONS; i++)
    {
        optionBoxes[i] = TextBox("Option " + std::to_string(i + 1));
        optionBoxes[i].setMaxLength(PollPost::MAX_OPTION_LENGTH);
    }
    noticeTitleBox.setMaxLength(NoticePost::MAX_TITLE_LENGTH);
    noticeBodyBox.setMaxLength(200);
    noticeBodyBox.setShowCounter(true);
    itemBox.setMaxLength(LostFoundPost::MAX_NAME_LENGTH);
    placeBox.setMaxLength(LostFoundPost::MAX_NAME_LENGTH);
    eventTitleBox.setMaxLength(EventPost::MAX_TITLE_LENGTH);
    eventWhenBox.setMaxLength(16);
    eventVenueBox.setMaxLength(EventPost::MAX_VENUE_LENGTH);
    zoomSlider.setValue(0.0f);
    strengthSlider.setValue(filterStrength[0]);

    // C2: the pictures in the app image folder.
    DynamicArray<std::string> all = services().images.listAppImages();
    for (std::size_t i = 0; i < all.size() && static_cast<int>(i) < MAX_APP_IMAGES; i++)
    {
        appImages.push_back(all[i]);
        appImageButtons.push_back(Button("", Button::TEXT));
    }

    selectKind(PostDraft::PHOTO);
}

NewPostScreen::~NewPostScreen()
{
    if (hasPreviewTexture)
    {
        UnloadTexture(previewTexture);
    }
    clearCarousel();   // a draft that was never shared leaves no files behind
    discardDraftVideo();
}

std::string NewPostScreen::getTitle() const
{
    return "New post";
}

bool NewPostScreen::hasChip(int chipKind)
{
    return chipKind != PostDraft::ANONYMOUS;
}

void NewPostScreen::selectKind(int newKind)
{
    kind = newKind;
    for (int i = 0; i < KIND_COUNT; i++)
    {
        kindChips[i].setSelected(i == kind);
    }
}

// ---------------------------------------------------------------------------
// Pictures (C2, C3, C4)
// ---------------------------------------------------------------------------

void NewPostScreen::usePicture(const Picture& picture, const std::string& name)
{
    if (picture.isEmpty())
    {
        manager.showToast("That picture could not be read.");
        return;
    }
    editor.setPicture(picture);                     // the editor keeps a deep copy
    previewSource = picture.shrunkTo(PREVIEW_PIXELS);
    pictureName = name;
    hasPicture = true;
    zoomSlider.setValue(0.0f);
    previewDirty = true;
}

void NewPostScreen::addCarouselPicture(const std::string& imageName)
{
    if (static_cast<int>(carouselPictures.size()) >= CarouselPost::MAX_PICTURES)
    {
        manager.showToast("A carousel has at most 5 pictures.");
        return;
    }
    carouselPictures.push_back(imageName);
    carouselDropped.push_back(Picture());                 // nothing kept in memory
    carouselThumbnails.push_back(Texture2D{ 0, 0, 0, 0, 0 });
}

void NewPostScreen::addDroppedCarouselPicture(const Picture& picture)
{
    if (static_cast<int>(carouselPictures.size()) >= CarouselPost::MAX_PICTURES)
    {
        manager.showToast("A carousel has at most 5 pictures.");
        return;
    }
    // Square, like the editor's crop. Kept in memory only: it is saved
    // into the app's image folder when the post is shared.
    Picture square = picture.cropSquare(1.0f, 0.0f, 0.0f);
    carouselPictures.push_back("");
    carouselDropped.push_back(square);
    carouselThumbnails.push_back(makeTexture(square.shrunkTo(THUMBNAIL_PIXELS)));
}

void NewPostScreen::removeLastCarouselPicture()
{
    if (carouselPictures.empty())
    {
        return;
    }
    if (carouselThumbnails.back().id != 0)
    {
        UnloadTexture(carouselThumbnails.back());
    }
    carouselPictures.pop_back();
    carouselDropped.pop_back();
    carouselThumbnails.pop_back();
}

void NewPostScreen::clearCarousel()
{
    while (!carouselPictures.empty())
    {
        removeLastCarouselPicture();
    }
}

// C2: a picture file dragged onto the window.
void NewPostScreen::receiveDroppedFile()
{
    if (!IsFileDropped())
    {
        return;
    }

    FilePathList files = LoadDroppedFiles();
    if (files.count > 0)
    {
        // A video goes to the video import (B1), anything else to the pictures.
        if (ImageStore::isVideoName(files.paths[0]))
        {
            receiveVideoFile(files.paths[0]);
        }
        else
        {
            receivePictureFile(files.paths[0]);   // the same import as "Browse computer..."
        }
    }
    UnloadDroppedFiles(files);   // raylib gave us memory for the list; give it back
}

// B10: the Windows "Open" dialog. The NativeFilePicker only returns a path;
// the picture is then imported exactly like a dropped file.
void NewPostScreen::browseForPicture()
{
    std::string path;
    if (NativeFilePicker::choosePicture(GetWindowHandle(), path))
    {
        receivePictureFile(path);
    }
    // Cancel: nothing happens, the draft stays exactly as it was.
}

// The ONE import path for a picture file from outside the app (drag-and-drop
// or B10). The ImageStore reads the file into a Picture (a value in memory);
// nothing is saved until Share, so the ImageStore stays the only owner of
// saved post pictures.
void NewPostScreen::receivePictureFile(const std::string& path)
{
    if (!IsFileExtension(path.c_str(), ".png;.jpg;.jpeg;.PNG;.JPG;.JPEG"))
    {
        manager.showToast("Only PNG and JPG pictures can be used.");
        return;
    }
    Picture picture = services().images.readPictureFile(path);
    if (kind == PostDraft::CAROUSEL)
    {
        // Kept in memory until Share (no file is written yet).
        if (picture.isEmpty())
        {
            manager.showToast("That picture could not be read.");
        }
        else
        {
            addDroppedCarouselPicture(picture);
        }
    }
    else
    {
        selectKind(PostDraft::PHOTO);
        usePicture(picture, GetFileName(path.c_str()));
    }
}

// ---------------------------------------------------------------------------
// Video (B1)
// ---------------------------------------------------------------------------

void NewPostScreen::browseForVideo()
{
    std::string path;
    if (NativeFilePicker::chooseVideo(GetWindowHandle(), path, "Choose a video for your post"))
    {
        receiveVideoFile(path);
    }
}

// The ONE import path for a video (browse or drag-and-drop). Unlike a
// picture, a video is copied into the app straight away: it is far too big
// to keep in memory until Share. discardDraftVideo() removes it again if it
// is never shared.
void NewPostScreen::receiveVideoFile(const std::string& path)
{
    selectKind(PostDraft::VIDEO);
    discardDraftVideo();   // an earlier, unshared choice
    VideoClip clip = services().images.importVideo(path, "posts", ImageStore::MAX_VIDEO_SECONDS);
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    draftVideo = clip;
    if (!videoPreview.load(services().images.getFilePath(clip.getVideoName())))
    {
        manager.showToast("The video was added, but its preview cannot be shown.");
    }
}

void NewPostScreen::discardDraftVideo()
{
    videoPreview.unload();   // closes the file first (Windows cannot delete an open file)
    if (draftVideo.isEmpty())
    {
        return;
    }
    // Only deleted if no post uses them (a shared video is never deleted here).
    services().images.deleteIfUnused(draftVideo.getVideoName());
    services().images.deleteIfUnused(draftVideo.getThumbnailName());
    draftVideo = VideoClip();
}

float NewPostScreen::layoutVideoSection(float x, float y, float width)
{
    if (draftVideo.isEmpty())
    {
        chooseVideoButton.setText("Choose video...");
        chooseVideoButton.setBounds({ x, y, width, static_cast<float>(Theme::BUTTON_HEIGHT) });
        y += Theme::BUTTON_HEIGHT + Theme::SPACE_S;
        videoHintY = y;
        y += 44.0f;
    }
    else
    {
        float height = width * 0.75f;
        videoPreview.setBounds({ x, y, width, height });
        y += height + Theme::SPACE_S;
        videoHintY = y;
        y += 24.0f;
        float half = (width - Theme::SPACE_S) / 2.0f;
        chooseVideoButton.setText("Choose another...");
        chooseVideoButton.setBounds({ x, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
        removeVideoButton.setBounds({ x + half + Theme::SPACE_S, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
        y += Theme::BUTTON_HEIGHT + Theme::SPACE_L;
    }
    captionBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    return y;
}

// C3 + C4: gives an editor the crop and the chosen filters. The calls are
// CHAINED: setCrop() and addFilter() return the editor itself (*this).
// The same function sets up the small preview editor and the full-size one.
void NewPostScreen::setUpEditor(PictureEditor& target) const
{
    target.clearFilters().setCrop(1.0f + zoomSlider.getValue(), 0.0f, 0.0f);
    if (filterOn[0])
    {
        target.addFilter(new GrayscaleFilter(filterStrength[0]));
    }
    if (filterOn[1])
    {
        target.addFilter(new BrightnessFilter(filterStrength[1]));
    }
    if (filterOn[2])
    {
        target.addFilter(new ContrastFilter(filterStrength[2]));
    }
    if (filterOn[3])
    {
        target.addFilter(new BlurFilter(filterStrength[3]));
    }
}

// The preview is the crop + filters run on a SMALL copy, so it is quick.
// It is only worked out again when something changed.
void NewPostScreen::refreshPreview()
{
    if (!previewDirty || !hasPicture)
    {
        return;
    }
    previewDirty = false;

    PictureEditor previewEditor;
    previewEditor.setPicture(previewSource);
    setUpEditor(previewEditor);
    Picture result = previewEditor.makeResult();

    // Copy the pixels into graphics memory. raylib's Image only BORROWS our
    // bytes here; LoadTextureFromImage makes its own copy.
    if (hasPreviewTexture)
    {
        UnloadTexture(previewTexture);
        hasPreviewTexture = false;
    }
    if (!result.isEmpty())
    {
        Image image;
        image.data = const_cast<unsigned char*>(result.getBytes());
        image.width = result.getWidth();
        image.height = result.getHeight();
        image.mipmaps = 1;
        image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        previewTexture = LoadTextureFromImage(image);
        SetTextureFilter(previewTexture, TEXTURE_FILTER_BILINEAR);
        hasPreviewTexture = true;
    }
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

float NewPostScreen::layoutPictureSection(float x, float y, float width)
{
    float buttonHeight = static_cast<float>(Theme::BUTTON_HEIGHT);
    float half = (width - Theme::SPACE_M) / 2.0f;

    if (kind == PostDraft::CAROUSEL)
    {
        // A row of up to five thumbnails, then Add / Remove buttons.
        thumbnailsY = y;
        y += THUMBNAIL_SIZE + 24.0f;   // room for the "3 of 5 pictures" label
        choosePictureButton.setText("Add picture");
        choosePictureButton.setEnabled(static_cast<int>(carouselPictures.size()) < CarouselPost::MAX_PICTURES);
        choosePictureButton.setBounds({ x, y, half, buttonHeight });
        removeLastButton.setEnabled(!carouselPictures.empty());
        removeLastButton.setBounds({ x + half + Theme::SPACE_M, y, half, buttonHeight });
        y += buttonHeight + Theme::SPACE_M;
    }
    else
    {
        // A square preview (feature C3), at most 320 px.
        float size = width;
        if (size > MAX_PREVIEW_SIZE)
        {
            size = MAX_PREVIEW_SIZE;
        }
        previewArea = { x + (width - size) / 2.0f, y, size, size };
        y += size + Theme::SPACE_M;

        choosePictureButton.setText("Choose picture");
        choosePictureButton.setEnabled(true);
        if (hasPicture)
        {
            choosePictureButton.setBounds({ x, y, half, buttonHeight });
            cancelPictureButton.setBounds({ x + half + Theme::SPACE_M, y, half, buttonHeight });
        }
        else
        {
            choosePictureButton.setBounds({ x, y, width, buttonHeight });
        }
        y += buttonHeight + Theme::SPACE_M;
    }

    // B10: a picture from anywhere on the computer (Windows Open dialog).
    // A full carousel cannot take another picture, so the button is disabled.
    browseButton.setEnabled(kind != PostDraft::CAROUSEL ||
                            static_cast<int>(carouselPictures.size()) < CarouselPost::MAX_PICTURES);
    browseButton.setBounds({ x, y, width, buttonHeight });
    y += buttonHeight + Theme::SPACE_M;

    // The app-image picker (C2), opened with Choose / Add picture.
    pickerY = y;
    if (pickerOpen)
    {
        int perRow = static_cast<int>((width + Theme::SPACE_S) / (THUMBNAIL_SIZE + Theme::SPACE_S));
        if (perRow < 1)
        {
            perRow = 1;
        }
        for (std::size_t i = 0; i < appImageButtons.size(); i++)
        {
            int column = static_cast<int>(i) % perRow;
            int row = static_cast<int>(i) / perRow;
            appImageButtons[i].setBounds({ x + column * (THUMBNAIL_SIZE + Theme::SPACE_S),
                                           y + row * (THUMBNAIL_SIZE + Theme::SPACE_S), THUMBNAIL_SIZE, THUMBNAIL_SIZE });
        }
        int rows = (static_cast<int>(appImageButtons.size()) + perRow - 1) / perRow;
        y += rows * (THUMBNAIL_SIZE + Theme::SPACE_S) + Theme::SPACE_M;
    }

    if (kind == PostDraft::PHOTO)
    {
        // C3: crop zoom; C4: filter chips and the strength of the selected one.
        zoomLabelY = y;
        y += 22.0f;
        zoomSlider.setEnabled(hasPicture);
        zoomSlider.setBounds({ x + 6.0f, y, width - 12.0f, 24.0f });
        y += 24.0f + Theme::SPACE_M;

        filterTitleY = y;
        y += 22.0f;
        float chipX = x;
        for (int i = 0; i < FILTER_COUNT; i++)
        {
            float chipWidth = Fonts::measureWidth(filterChips[i].getText(), Theme::FONT_CAPTION + 1) + 26.0f;
            if (chipX + chipWidth > x + width)
            {
                chipX = x;
                y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_S;
            }
            filterChips[i].setEnabled(hasPicture);
            filterChips[i].setSelected(filterOn[i]);
            filterChips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
            chipX += chipWidth + Theme::SPACE_S;
        }
        y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_M;
        strengthLabelY = y;
        y += 22.0f;
        strengthSlider.setEnabled(hasPicture && filterOn[selectedFilter]);
        strengthSlider.setBounds({ x + 6.0f, y, width - 12.0f, 24.0f });
        y += 24.0f + Theme::SPACE_L;
    }

    captionBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    return y;
}

float NewPostScreen::layoutPollSection(float x, float y, float width)
{
    questionBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    for (int i = 0; i < MAX_POLL_OPTIONS; i++)
    {
        optionBoxes[i].setVisible(i < optionCount);
        if (i < optionCount)
        {
            optionBoxes[i].setBounds({ x, y, width, FIELD_HEIGHT });
            y += FIELD_HEIGHT + FIELD_GAP;
        }
    }
    float half = (width - Theme::SPACE_M) / 2.0f;
    addOptionButton.setEnabled(optionCount < MAX_POLL_OPTIONS);
    removeOptionButton.setEnabled(optionCount > 2);
    addOptionButton.setBounds({ x, y, half, 36.0f });
    removeOptionButton.setBounds({ x + half + Theme::SPACE_M, y, half, 36.0f });
    y += 36.0f + Theme::SPACE_L;
    return y;
}

float NewPostScreen::layoutLostFoundSection(float x, float y, float width)
{
    float chipX = x;
    for (int i = 0; i < 2; i++)
    {
        float chipWidth = Fonts::measureWidth(lostFoundChips[i].getText(), Theme::FONT_CAPTION + 1) + 36.0f;
        lostFoundChips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_M;
    itemBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    placeBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    captionBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    return y;
}

// X3: title, date and time, venue, and the details (the caption box).
float NewPostScreen::layoutEventSection(float x, float y, float width)
{
    eventTitleBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    eventWhenBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    eventVenueBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    captionBox.setBounds({ x, y, width, FIELD_HEIGHT });
    y += FIELD_HEIGHT + FIELD_GAP;
    return y;
}

// ---------------------------------------------------------------------------
// Publishing
// ---------------------------------------------------------------------------

void NewPostScreen::resetForm()
{
    discardDraftVideo();   // after a successful share this is already empty
    hasPicture = false;
    pictureName = "";
    editor.reset();
    previewSource = Picture();
    if (hasPreviewTexture)
    {
        UnloadTexture(previewTexture);
        hasPreviewTexture = false;
    }
    for (int i = 0; i < FILTER_COUNT; i++)
    {
        filterOn[i] = false;
    }
    clearCarousel();
    pickerOpen = false;
    captionBox.setText("");
    textBox.setText("");
    questionBox.setText("");
    for (int i = 0; i < MAX_POLL_OPTIONS; i++)
    {
        optionBoxes[i].setText("");
    }
    optionCount = 2;
    itemBox.setText("");
    placeBox.setText("");
    eventTitleBox.setText("");
    eventWhenBox.setText("");
    eventVenueBox.setText("");
    noticeTitleBox.setText("");
    noticeBodyBox.setText("");
    scroll.scrollToTop();
}

void NewPostScreen::share()
{
    AppServices& app = services();

    // C1: the screen only FILLS IN a draft; the PostFactory picks the class.
    PostDraft draft;
    draft.kind = static_cast<PostDraft::Kind>(kind);
    draft.caption = captionBox.getText();
    if (kind == PostDraft::TEXT)
    {
        draft.caption = textBox.getText();
    }
    else if (kind == PostDraft::POLL)
    {
        draft.caption = questionBox.getText();
        for (int i = 0; i < optionCount; i++)
        {
            draft.pollOptions.push_back(optionBoxes[i].getText());
        }
    }
    else if (kind == PostDraft::NOTICE)
    {
        draft.title = noticeTitleBox.getText();
        draft.caption = noticeBodyBox.getText();
    }
    else if (kind == PostDraft::LOST_FOUND)
    {
        draft.title = itemBox.getText();
        draft.place = placeBox.getText();
        draft.lost = lostOrFound == 0;
    }
    else if (kind == PostDraft::EVENT)
    {
        // X3: the factory checks the date text; the EventPost checks the rest.
        draft.title = eventTitleBox.getText();
        draft.when = eventWhenBox.getText();
        draft.place = eventVenueBox.getText();
        draft.caption = captionBox.getText();
    }
    else if (kind == PostDraft::VIDEO)
    {
        draft.video = draftVideo;   // B1: the files were imported when it was chosen
    }
    // Pictures saved by THIS share. If publishing fails after saving, they
    // are removed again, so a failed Share leaves no unused files.
    DynamicArray<std::string> savedNow;
    if (kind == PostDraft::CAROUSEL)
    {
        // In order: app images by name; dropped pictures are saved now.
        for (std::size_t i = 0; i < carouselPictures.size(); i++)
        {
            std::string name = carouselPictures[i];
            if (name.empty())
            {
                name = app.images.savePostPicture(carouselDropped[i]);
                if (ErrorState::hasError())
                {
                    break;   // a picture could not be saved: stop here
                }
                savedNow.push_back(name);
            }
            draft.imageNames.push_back(name);
        }
    }
    if (kind == PostDraft::PHOTO && !ErrorState::hasError())
    {
        if (!hasPicture)
        {
            ErrorState::report(ErrorState::VALIDATION, "Pick a picture first.");
        }
        else
        {
            // C2-C4: the full-size crop and filters, saved (copied) into
            // resources/images/posts by the ImageStore.
            setUpEditor(editor);
            std::string name = app.images.savePostPicture(editor.makeResult());
            if (!ErrorState::hasError())
            {
                savedNow.push_back(name);
                draft.imageNames.push_back(name);
            }
        }
    }
    if (!ErrorState::hasError())
    {
        app.posts.createPost(app.me(), draft);   // the post classes check every rule
    }
    if (ErrorState::hasError())
    {
        // Not published: the problem is shown and the pictures saved by this
        // share are removed again (no post uses them).
        std::string message = ErrorState::getMessage();
        ErrorState::clear();
        for (std::size_t i = 0; i < savedNow.size(); i++)
        {
            app.images.deleteIfUnused(savedNow[i]);
        }
        manager.showToast(message);
        return;
    }

    // A shared video now belongs to its post: resetForm() must not delete it.
    if (kind == PostDraft::VIDEO)
    {
        videoPreview.unload();
        draftVideo = VideoClip();
    }

    // Publishing returns to Home with the feed refreshed (handbook section 2).
    manager.showToast("Your post was shared.");
    resetForm();
    manager.switchTab(ScreenManager::HOME_TAB);
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

void NewPostScreen::update(Rectangle area)
{
    receiveDroppedFile();

    // Feature X2: the ACCOUNT answers whether it may post notices.
    Account* me = services().users.findAccount(services().me());
    bool canPostNotice = me != nullptr && me->canPostNotice();
    kindChips[PostDraft::NOTICE].setEnabled(canPostNotice);
    if (!canPostNotice && kind == PostDraft::NOTICE)
    {
        selectKind(PostDraft::PHOTO);
    }

    scroll.setBounds(area);
    scroll.update();

    contentX = area.x + Theme::SPACE_L;
    float x = contentX;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_L;

    // Kind chips, wrapping onto a second row when needed.
    kindTitleY = y;
    y += 22.0f;
    float chipX = x;
    for (int i = 0; i < KIND_COUNT; i++)
    {
        if (!hasChip(i))
        {
            continue;
        }
        float chipWidth = Fonts::measureWidth(kindChips[i].getText(), Theme::FONT_CAPTION + 1) + 26.0f;
        if (chipX + chipWidth > x + width)
        {
            chipX = x;
            y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_S;
        }
        kindChips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_XL;

    // The section for the chosen kind.
    sectionTitleY = y;
    y += 22.0f;
    if (kind == PostDraft::PHOTO || kind == PostDraft::CAROUSEL)
    {
        y = layoutPictureSection(x, y, width);
    }
    else if (kind == PostDraft::TEXT)
    {
        textBox.setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + FIELD_GAP;
    }
    else if (kind == PostDraft::POLL)
    {
        y = layoutPollSection(x, y, width);
    }
    else if (kind == PostDraft::NOTICE)
    {
        noticeTitleBox.setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + FIELD_GAP;
        noticeBodyBox.setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + FIELD_GAP;
    }
    else if (kind == PostDraft::LOST_FOUND)
    {
        y = layoutLostFoundSection(x, y, width);
    }
    else if (kind == PostDraft::EVENT)
    {
        y = layoutEventSection(x, y, width);
    }
    else if (kind == PostDraft::VIDEO)
    {
        y = layoutVideoSection(x, y, width);
    }

    shareButton.setBounds({ x, y, width, static_cast<float>(Theme::BUTTON_HEIGHT) });
    y += Theme::BUTTON_HEIGHT + Theme::SPACE_XL;
    scroll.setContentHeight(y - scroll.getContentTop());

    // ----- Input -----
    float zoomBefore = zoomSlider.getValue();
    float strengthBefore = strengthSlider.getValue();
    // A widget's "was clicked" is only cleared by its own update(). The Cancel
    // button and the gallery pictures are NOT updated while hidden, so an old
    // click would stay true and fire again when they reappear. So their clicks
    // are read right after update(), in the same frame, and kept here.
    bool cancelClicked = false;
    int pickedImage = -1;                // index into appImages, -1 = none
    scroll.beginInput();
    for (int i = 0; i < KIND_COUNT; i++)
    {
        if (hasChip(i))
        {
            kindChips[i].update();
        }
    }
    if (kind == PostDraft::PHOTO || kind == PostDraft::CAROUSEL)
    {
        choosePictureButton.update();
        browseButton.update();
        if (pickerOpen)
        {
            for (std::size_t i = 0; i < appImageButtons.size(); i++)
            {
                appImageButtons[i].update();
                if (appImageButtons[i].wasClicked() && pickedImage == -1)
                {
                    pickedImage = static_cast<int>(i);
                }
            }
        }
        if (kind == PostDraft::PHOTO)
        {
            if (hasPicture)
            {
                cancelPictureButton.update();
                cancelClicked = cancelPictureButton.wasClicked();
            }
            zoomSlider.update();
            for (int i = 0; i < FILTER_COUNT; i++)
            {
                filterChips[i].update();
            }
            strengthSlider.update();
        }
        else
        {
            removeLastButton.update();
        }
        captionBox.update();
    }
    else if (kind == PostDraft::TEXT)
    {
        textBox.update();
    }
    else if (kind == PostDraft::POLL)
    {
        questionBox.update();
        for (int i = 0; i < optionCount; i++)
        {
            optionBoxes[i].update();
        }
        addOptionButton.update();
        removeOptionButton.update();
    }
    else if (kind == PostDraft::NOTICE)
    {
        noticeTitleBox.update();
        noticeBodyBox.update();
    }
    else if (kind == PostDraft::LOST_FOUND)
    {
        lostFoundChips[0].update();
        lostFoundChips[1].update();
        itemBox.update();
        placeBox.update();
        captionBox.update();
    }
    else if (kind == PostDraft::EVENT)
    {
        eventTitleBox.update();
        eventWhenBox.update();
        eventVenueBox.update();
        captionBox.update();
    }
    else if (kind == PostDraft::VIDEO)
    {
        chooseVideoButton.update();
        if (!draftVideo.isEmpty())
        {
            videoPreview.update();
            removeVideoButton.update();
        }
        captionBox.update();
    }
    shareButton.update();
    scroll.endInput();

    // ----- React -----
    for (int i = 0; i < KIND_COUNT; i++)
    {
        if (hasChip(i) && kindChips[i].wasClicked())
        {
            selectKind(i);
            pickerOpen = false;
        }
    }
    if (choosePictureButton.wasClicked())
    {
        pickerOpen = !pickerOpen;
    }
    if (kind == PostDraft::VIDEO && chooseVideoButton.wasClicked())
    {
        videoPreview.pause();
        browseForVideo();   // waits here until the dialog is closed
    }
    if (kind == PostDraft::VIDEO && !draftVideo.isEmpty() && removeVideoButton.wasClicked())
    {
        discardDraftVideo();
    }
    if ((kind == PostDraft::PHOTO || kind == PostDraft::CAROUSEL) && browseButton.wasClicked())
    {
        pickerOpen = false;     // the in-app gallery closes; the Windows dialog opens
        browseForPicture();     // waits here until the dialog is closed
    }
    // Only a gallery click made THIS frame (the gallery was open and updated).
    if (pickerOpen && pickedImage != -1)
    {
        if (kind == PostDraft::CAROUSEL)
        {
            addCarouselPicture(appImages[pickedImage]);   // used by name, not copied
        }
        else
        {
            usePicture(services().images.getPicture(appImages[pickedImage]), appImages[pickedImage]);
            pickerOpen = false;
        }
    }
    if (kind == PostDraft::PHOTO && hasPicture && cancelClicked)
    {
        // Cancel costs nothing: the original picture was never changed (C3).
        hasPicture = false;
        editor.reset();
        if (hasPreviewTexture)
        {
            UnloadTexture(previewTexture);
            hasPreviewTexture = false;
        }
    }
    if (kind == PostDraft::CAROUSEL && removeLastButton.wasClicked() && !carouselPictures.empty())
    {
        removeLastCarouselPicture();
    }
    for (int i = 0; i < FILTER_COUNT; i++)
    {
        if (filterChips[i].wasClicked())
        {
            // Off -> on (and selected); on and selected -> off; on -> selected.
            if (!filterOn[i])
            {
                filterOn[i] = true;
                selectedFilter = i;
            }
            else if (selectedFilter == i)
            {
                filterOn[i] = false;
            }
            else
            {
                selectedFilter = i;
            }
            strengthSlider.setValue(filterStrength[selectedFilter]);
            strengthBefore = strengthSlider.getValue();
            previewDirty = true;
        }
    }
    if (strengthSlider.getValue() != strengthBefore)
    {
        filterStrength[selectedFilter] = strengthSlider.getValue();
        previewDirty = true;
    }
    if (zoomSlider.getValue() != zoomBefore)
    {
        previewDirty = true;
    }
    if (addOptionButton.wasClicked() && optionCount < MAX_POLL_OPTIONS)
    {
        optionCount++;
    }
    if (removeOptionButton.wasClicked() && optionCount > 2)
    {
        optionCount--;
        optionBoxes[optionCount].setText("");
    }
    for (int i = 0; i < 2; i++)
    {
        if (lostFoundChips[i].wasClicked())
        {
            lostOrFound = i;
            lostFoundChips[0].setSelected(i == 0);
            lostFoundChips[1].setSelected(i == 1);
        }
    }
    refreshPreview();
    if (shareButton.wasClicked())
    {
        share();
    }
}

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------

// A plain "+" made of two short lines (the PLUS icon has a box around it,
// which looks doubled inside an empty slot).
static void drawPlainPlus(Vector2 centre, float size, Color colour)
{
    float half = size / 2.0f;
    DrawLineEx({ centre.x - half, centre.y }, { centre.x + half, centre.y }, 1.6f, colour);
    DrawLineEx({ centre.x, centre.y - half }, { centre.x, centre.y + half }, 1.6f, colour);
}

void NewPostScreen::drawPictureSection() const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    Color textFaint = Widget::toRaylib(theme.getTextFaint());
    Color hairline = Widget::toRaylib(theme.getHairline());

    if (kind == PostDraft::CAROUSEL)
    {
        // Five slots: filled ones show the picture with its number, empty
        // ones are quiet cards with a "+".
        float x = contentX;
        for (int i = 0; i < CarouselPost::MAX_PICTURES; i++)
        {
            Rectangle slot = { x + i * (THUMBNAIL_SIZE + 8.0f), thumbnailsY, THUMBNAIL_SIZE, THUMBNAIL_SIZE };
            if (i < static_cast<int>(carouselPictures.size()))
            {
                if (carouselPictures[i].empty())
                {
                    // A dropped picture (still in memory): its own thumbnail.
                    const Texture2D& thumb = carouselThumbnails[i];
                    DrawTexturePro(thumb, { 0.0f, 0.0f, static_cast<float>(thumb.width), static_cast<float>(thumb.height) },
                                   slot, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
                }
                else
                {
                    TextureCache::drawPicture(carouselPictures[i], slot);
                }
                DrawRectangleLinesEx(slot, 1.0f, hairline);
                // Its place in the carousel, in a small dark circle.
                Vector2 badge = { slot.x + 12.0f, slot.y + 12.0f };
                DrawCircleV(badge, 9.0f, Color{ 0, 0, 0, 150 });
                Fonts::drawTextCentred(std::to_string(i + 1), { badge.x - 9.0f, badge.y - 9.0f, 18.0f, 18.0f },
                                       Theme::FONT_FINE, WHITE, true);
            }
            else
            {
                UiDraw::card(slot, 10.0f);
                drawPlainPlus({ slot.x + slot.width / 2.0f, slot.y + slot.height / 2.0f }, 16.0f, textFaint);
            }
        }
        // "2 of 5 pictures" in the text colour, the hint after it muted.
        std::string count = std::to_string(carouselPictures.size()) + " of 5 pictures";
        float labelY = thumbnailsY + THUMBNAIL_SIZE + 4.0f;
        Fonts::drawText(count, x, labelY, Theme::FONT_META, textMain, true);
        Fonts::drawText("  -  drop, choose or browse", x + Fonts::measureWidth(count, Theme::FONT_META, true), labelY,
                        Theme::FONT_META, textMuted);
        choosePictureButton.draw();
        removeLastButton.draw();
    }
    else if (hasPicture && hasPreviewTexture)
    {
        // The cropped, filtered preview inside a square crop frame (C3).
        DrawTexturePro(previewTexture, { 0.0f, 0.0f, static_cast<float>(previewTexture.width),
                                         static_cast<float>(previewTexture.height) },
                       previewArea, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
        // The frame uses the text colour (white on dark, black on light), so the
        // corners also show where they stick out onto the page.
        Color frame = Widget::toRaylib(theme.getTextMain(), 0.85f);
        float corner = 22.0f;
        float px = previewArea.x;
        float py = previewArea.y;
        float size = previewArea.width;
        DrawRectangleLinesEx(previewArea, 1.0f, Widget::toRaylib(theme.getTextMain(), 0.45f));
        DrawLineEx({ px, py }, { px + corner, py }, 3.0f, frame);
        DrawLineEx({ px, py }, { px, py + corner }, 3.0f, frame);
        DrawLineEx({ px + size, py }, { px + size - corner, py }, 3.0f, frame);
        DrawLineEx({ px + size, py }, { px + size, py + corner }, 3.0f, frame);
        DrawLineEx({ px, py + size }, { px + corner, py + size }, 3.0f, frame);
        DrawLineEx({ px, py + size }, { px, py + size - corner }, 3.0f, frame);
        DrawLineEx({ px + size, py + size }, { px + size - corner, py + size }, 3.0f, frame);
        DrawLineEx({ px + size, py + size }, { px + size, py + size - corner }, 3.0f, frame);

        std::string label = Fonts::fitText(pictureName, size - 40.0f, Theme::FONT_CAPTION);
        Rectangle tag = { px + 10.0f, py + 10.0f, Fonts::measureWidth(label, Theme::FONT_CAPTION) + 16.0f, 22.0f };
        Widget::drawRoundedRect(tag, 11.0f, Color{ 0, 0, 0, 120 });
        Fonts::drawTextCentred(label, tag, Theme::FONT_CAPTION, WHITE);
        choosePictureButton.draw();
        cancelPictureButton.draw();
    }
    else
    {
        // No picture yet: a drop zone (a card, like the empty states elsewhere).
        UiDraw::card(previewArea, static_cast<float>(Theme::RADIUS_CARD));
        Vector2 centre = { previewArea.x + previewArea.width / 2.0f, previewArea.y + previewArea.height / 2.0f - 22.0f };
        DrawCircleV(centre, 30.0f, Widget::toRaylib(theme.getPrimarySoft()));
        drawPlainPlus(centre, 22.0f, textMain);
        Fonts::drawTitleCentred("Add a picture", { previewArea.x, centre.y + 42.0f, previewArea.width, 22.0f },
                                Theme::FONT_BODY + 1, textMain);
        std::string hint = Fonts::fitText("Drop a PNG or JPG here, or choose one below", previewArea.width - 32.0f,
                                          Theme::FONT_META);
        Fonts::drawTextCentred(hint, { previewArea.x, centre.y + 66.0f, previewArea.width, 18.0f }, Theme::FONT_META,
                               textMuted);
        choosePictureButton.draw();
    }
    browseButton.draw();   // B10, under the picture buttons in every case

    if (pickerOpen)
    {
        for (std::size_t i = 0; i < appImageButtons.size(); i++)
        {
            Rectangle thumb = appImageButtons[i].getBounds();
            TextureCache::drawPicture(appImages[i], thumb);
            DrawRectangleLinesEx(thumb, 1.0f, hairline);
            if (appImageButtons[i].isHovered())
            {
                DrawRectangleLinesEx(thumb, 2.0f, textMain);
            }
        }
    }

    if (kind == PostDraft::PHOTO)
    {
        // Each slider has a label row: the name on the left, its value on the right.
        float rowWidth = zoomSlider.getBounds().width + 12.0f;
        int zoomPercent = static_cast<int>((1.0f + zoomSlider.getValue()) * 100.0f + 0.5f);
        drawValueRow("Crop zoom", std::to_string(zoomPercent) + "%", contentX, zoomLabelY, rowWidth, hasPicture);
        zoomSlider.draw();

        drawSectionTitle("FILTERS", contentX, filterTitleY);
        std::string stackHint = "Stack as many as you like";
        Fonts::drawText(stackHint, contentX + rowWidth - Fonts::measureWidth(stackHint, Theme::FONT_FINE), filterTitleY,
                        Theme::FONT_FINE, textFaint);
        for (int i = 0; i < FILTER_COUNT; i++)
        {
            filterChips[i].draw();
        }
        // A small orange dot under the filter whose strength the slider shows.
        if (filterOn[selectedFilter])
        {
            Rectangle chip = filterChips[selectedFilter].getBounds();
            DrawCircleV({ chip.x + chip.width / 2.0f, chip.y + chip.height + 5.0f }, 2.5f,
                        Widget::toRaylib(theme.getAccent()));
        }
        int percent = static_cast<int>(strengthSlider.getValue() * 100.0f + 0.5f);
        if (filterOn[selectedFilter])
        {
            drawValueRow(filterChips[selectedFilter].getText() + " strength", std::to_string(percent) + "%", contentX,
                         strengthLabelY, rowWidth, true);
        }
        else
        {
            drawValueRow("Strength", "Turn a filter on", contentX, strengthLabelY, rowWidth, false);
        }
        strengthSlider.draw();
    }
}

// One label row above a slider: name on the left, value on the right.
// A row whose slider cannot be used yet is drawn muted.
void NewPostScreen::drawValueRow(const std::string& name, const std::string& value, float x, float y, float width,
                                 bool active) const
{
    const Theme& theme = Theme::current();
    Color nameColour = Widget::toRaylib(theme.getTextMain());
    if (!active)
    {
        nameColour = Widget::toRaylib(theme.getTextMuted());
    }
    Fonts::drawText(name, x, y, Theme::FONT_BODY, nameColour, true);
    Fonts::drawText(value, x + width - Fonts::measureWidth(value, Theme::FONT_META), y + 1.0f, Theme::FONT_META,
                    Widget::toRaylib(theme.getTextMuted()));
}

void NewPostScreen::draw(Rectangle area) const
{
    (void)area;
    scroll.beginDraw();

    drawSectionTitle("KIND OF POST", contentX, kindTitleY);
    for (int i = 0; i < KIND_COUNT; i++)
    {
        if (hasChip(i))
        {
            kindChips[i].draw();
        }
    }

    if (kind == PostDraft::PHOTO || kind == PostDraft::CAROUSEL)
    {
        drawSectionTitle("PICTURE", contentX, sectionTitleY);
        drawPictureSection();
        captionBox.draw();
    }
    else if (kind == PostDraft::TEXT)
    {
        drawSectionTitle("MESSAGE", contentX, sectionTitleY);
        textBox.draw();
    }
    else if (kind == PostDraft::POLL)
    {
        drawSectionTitle("POLL", contentX, sectionTitleY);
        questionBox.draw();
        for (int i = 0; i < optionCount; i++)
        {
            optionBoxes[i].draw();
        }
        addOptionButton.draw();
        removeOptionButton.draw();
    }
    else if (kind == PostDraft::NOTICE)
    {
        drawSectionTitle("NOTICE (PINNED FOR EVERYONE)", contentX, sectionTitleY);
        noticeTitleBox.draw();
        noticeBodyBox.draw();
    }
    else if (kind == PostDraft::LOST_FOUND)
    {
        drawSectionTitle("LOST OR FOUND ITEM", contentX, sectionTitleY);
        lostFoundChips[0].draw();
        lostFoundChips[1].draw();
        itemBox.draw();
        placeBox.draw();
        captionBox.draw();
    }
    else if (kind == PostDraft::EVENT)
    {
        drawSectionTitle("EVENT", contentX, sectionTitleY);
        eventTitleBox.draw();
        eventWhenBox.draw();
        eventVenueBox.draw();
        captionBox.draw();
    }
    else if (kind == PostDraft::VIDEO)
    {
        const Theme& theme = Theme::current();
        drawSectionTitle("VIDEO", contentX, sectionTitleY);
        std::string hint = "MP4, MOV, M4V, WMV or AVI, up to 60 seconds and 50 MB. "
                           "You can also drag a video onto the window.";
        if (!draftVideo.isEmpty())
        {
            videoPreview.draw();
            hint = "Length " + draftVideo.getDurationLabel() + ". Click the video to play or pause it.";
        }
        Rectangle chooseArea = chooseVideoButton.getBounds();
        float hintWidth = draftVideo.isEmpty() ? chooseArea.width : chooseArea.width * 2.0f + Theme::SPACE_S;
        DynamicArray<std::string> lines = Fonts::wrapText(hint, hintWidth, Theme::FONT_CAPTION + 1);
        for (std::size_t i = 0; i < lines.size() && i < 2; i++)
        {
            Fonts::drawText(lines[i], contentX, videoHintY + 2.0f + i * 18.0f, Theme::FONT_CAPTION + 1,
                            Widget::toRaylib(theme.getTextMuted()));
        }
        chooseVideoButton.draw();
        if (!draftVideo.isEmpty())
        {
            removeVideoButton.draw();
        }
        captionBox.draw();
    }

    shareButton.draw();

    scroll.endDraw();
    scroll.draw();
}
