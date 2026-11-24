#include "ui/screens/NewPostScreen.h"

#include "core/Theme.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/Widget.h"

static const float FIELD_HEIGHT = 46.0f;
static const float FIELD_GAP = 28.0f;      // includes room for an error line
static const float MAX_PREVIEW_SIZE = 320.0f;
static const float THUMBNAIL_SIZE = 64.0f;

NewPostScreen::NewPostScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      kind(PostCard::PHOTO),
      hasPicture(false), pictureSeed(0), pictureName(""), carouselCount(0),
      choosePictureButton("Choose picture", Button::SECONDARY),
      cancelPictureButton("Cancel", Button::SECONDARY),
      removeLastButton("Remove last", Button::SECONDARY),
      filter(PostCard::FILTER_NONE),
      previewArea({ 0, 0, 0, 0 }),
      captionBox("Write a caption..."),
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
      shareButton("Share", Button::PRIMARY),
      contentX(0.0f), kindTitleY(0.0f), sectionTitleY(0.0f), filterTitleY(0.0f),
      strengthLabelY(0.0f), thumbnailsY(0.0f)
{
    const char* kindNames[KIND_COUNT] = { "Photo", "Text", "Carousel", "Poll", "Notice", "Lost & Found" };
    for (int i = 0; i < KIND_COUNT; i++)
    {
        kindChips[i] = Button(kindNames[i], Button::CHIP);
    }

    kindChips[PostCard::NOTICE].setTooltip("Only Faculty, Society and Admin accounts can post notices");

    const char* filterNames[FILTER_COUNT] = { "None", "Grayscale", "Brightness", "Contrast", "Blur" };
    for (int i = 0; i < FILTER_COUNT; i++)
    {
        filterChips[i] = Button(filterNames[i], Button::CHIP);
    }

    lostFoundChips[0] = Button("Lost", Button::CHIP);
    lostFoundChips[1] = Button("Found", Button::CHIP);

    captionBox.setMaxLength(200);
    captionBox.setShowCounter(true);
    textBox.setMaxLength(280);           // a text post has a character limit (P2)
    textBox.setShowCounter(true);
    questionBox.setMaxLength(120);
    for (int i = 0; i < PostCard::MAX_POLL_OPTIONS; i++)
    {
        optionBoxes[i] = TextBox("Option " + std::to_string(i + 1));
        optionBoxes[i].setMaxLength(40);
    }
    noticeTitleBox.setMaxLength(80);
    noticeBodyBox.setMaxLength(200);
    noticeBodyBox.setShowCounter(true);
    itemBox.setMaxLength(60);
    placeBox.setMaxLength(60);
    strengthSlider.setValue(0.7f);

    selectKind(PostCard::PHOTO);
    selectFilter(PostCard::FILTER_NONE);
    lostFoundChips[0].setSelected(true);
}

std::string NewPostScreen::getTitle() const
{
    return "New post";
}

void NewPostScreen::selectKind(int newKind)
{
    kind = newKind;
    for (int i = 0; i < KIND_COUNT; i++)
    {
        kindChips[i].setSelected(i == kind);
    }
}

void NewPostScreen::selectFilter(int newFilter)
{
    filter = newFilter;
    for (int i = 0; i < FILTER_COUNT; i++)
    {
        filterChips[i].setSelected(i == filter);
    }
    strengthSlider.setEnabled(filter != PostCard::FILTER_NONE);
}

// Feature C2: a picture file dragged onto the window. Stage 2 only remembers
// its name; in Stage 3 the ImageStore copies it into the app's image folder.
void NewPostScreen::receiveDroppedFile()
{
    if (!IsFileDropped())
    {
        return;
    }

    FilePathList files = LoadDroppedFiles();
    if (files.count > 0)
    {
        const char* path = files.paths[0];
        if (IsFileExtension(path, ".png;.jpg;.jpeg;.PNG;.JPG;.JPEG"))
        {
            pictureName = GetFileName(path);
            pictureSeed = static_cast<int>(pictureName.size());
            if (kind == PostCard::CAROUSEL)
            {
                if (carouselCount < PostCard::MAX_PICTURES)
                {
                    carouselCount++;
                }
            }
            else
            {
                selectKind(PostCard::PHOTO);
                hasPicture = true;
            }
            manager.showToast("Picture added: " + pictureName);
        }
        else
        {
            manager.showToast("Only PNG and JPG pictures can be used.");
        }
    }
    UnloadDroppedFiles(files);   // raylib gave us memory for the list; give it back
}

float NewPostScreen::layoutPictureSection(float x, float y, float width)
{
    float buttonHeight = static_cast<float>(Theme::BUTTON_HEIGHT);

    if (kind == PostCard::CAROUSEL)
    {
        // A row of up to five thumbnails, then Add / Remove buttons.
        thumbnailsY = y;
        y += THUMBNAIL_SIZE + 24.0f;   // room for the "3 of 5 pictures" label
        float half = (width - Theme::SPACE_M) / 2.0f;
        choosePictureButton.setText("Add picture");
        choosePictureButton.setEnabled(carouselCount < PostCard::MAX_PICTURES);
        choosePictureButton.setBounds({ x, y, half, buttonHeight });
        removeLastButton.setEnabled(carouselCount > 0);
        removeLastButton.setBounds({ x + half + Theme::SPACE_M, y, half, buttonHeight });
        y += buttonHeight + Theme::SPACE_L;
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

        float half = (width - Theme::SPACE_M) / 2.0f;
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
        y += buttonHeight + Theme::SPACE_L;

        // Filters (feature C4) - only useful once there is a picture.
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
            filterChips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
            chipX += chipWidth + Theme::SPACE_S;
        }
        y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_M;
        strengthLabelY = y;
        y += 22.0f;
        strengthSlider.setEnabled(hasPicture && filter != PostCard::FILTER_NONE);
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
    for (int i = 0; i < PostCard::MAX_POLL_OPTIONS; i++)
    {
        optionBoxes[i].setVisible(i < optionCount);
        if (i < optionCount)
        {
            optionBoxes[i].setBounds({ x, y, width, FIELD_HEIGHT });
            y += FIELD_HEIGHT + FIELD_GAP;
        }
    }
    float half = (width - Theme::SPACE_M) / 2.0f;
    addOptionButton.setEnabled(optionCount < PostCard::MAX_POLL_OPTIONS);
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

void NewPostScreen::resetForm()
{
    hasPicture = false;
    pictureName = "";
    carouselCount = 0;
    captionBox.setText("");
    textBox.setText("");
    questionBox.setText("");
    for (int i = 0; i < PostCard::MAX_POLL_OPTIONS; i++)
    {
        optionBoxes[i].setText("");
    }
    optionCount = 2;
    itemBox.setText("");
    placeBox.setText("");
    noticeTitleBox.setText("");
    noticeBodyBox.setText("");
    selectFilter(PostCard::FILTER_NONE);
    scroll.scrollToTop();
}

void NewPostScreen::share()
{
    // Check that the chosen kind has what it needs. (The detailed rules -
    // for example the exact length limits - belong to the Post classes.)
    bool ready = true;
    if (kind == PostCard::PHOTO && !hasPicture)
    {
        manager.showToast("Choose a picture first.");
        ready = false;
    }
    else if (kind == PostCard::CAROUSEL && carouselCount < 2)
    {
        manager.showToast("A carousel needs at least two pictures.");
        ready = false;
    }
    else if (kind == PostCard::TEXT && textBox.getText().empty())
    {
        textBox.setError("Write something to share.");
        ready = false;
    }
    else if (kind == PostCard::POLL)
    {
        if (questionBox.getText().empty())
        {
            questionBox.setError("Every poll needs a question.");
            ready = false;
        }
        for (int i = 0; i < optionCount; i++)
        {
            if (optionBoxes[i].getText().empty())
            {
                optionBoxes[i].setError("Fill in this option or remove it.");
                ready = false;
            }
        }
    }
    else if (kind == PostCard::NOTICE)
    {
        if (noticeTitleBox.getText().empty())
        {
            noticeTitleBox.setError("A notice needs a title.");
            ready = false;
        }
        if (noticeBodyBox.getText().empty())
        {
            noticeBodyBox.setError("Add the details of the notice.");
            ready = false;
        }
    }
    else if (kind == PostCard::LOST_FOUND)
    {
        if (itemBox.getText().empty())
        {
            itemBox.setError("Say what the item is.");
            ready = false;
        }
        if (placeBox.getText().empty())
        {
            placeBox.setError("Say where it was lost or found.");
            ready = false;
        }
    }

    if (!ready)
    {
        return;
    }

    // Publishing returns to Home with the feed refreshed (handbook section 2).
    manager.showToast("Your post was shared.");
    resetForm();
    manager.switchTab(ScreenManager::HOME_TAB);
}

void NewPostScreen::update(Rectangle area)
{
    receiveDroppedFile();

    // Feature X2: only Faculty, Society and Admin accounts may post notices.
    // Checked every frame, because Switch account (A7) can change the user.
    // (In Stage 3 this is a virtual permission question on the Account.)
    std::string type = SampleContent::getPersonType(SampleContent::getCurrentUser());
    bool canPostNotice = (type == "Faculty" || type == "Society" || type == "Admin");
    kindChips[PostCard::NOTICE].setEnabled(canPostNotice);
    if (!canPostNotice && kind == PostCard::NOTICE)
    {
        selectKind(PostCard::PHOTO);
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
    if (kind == PostCard::PHOTO || kind == PostCard::CAROUSEL)
    {
        y = layoutPictureSection(x, y, width);
    }
    else if (kind == PostCard::TEXT)
    {
        textBox.setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + FIELD_GAP;
    }
    else if (kind == PostCard::POLL)
    {
        y = layoutPollSection(x, y, width);
    }
    else if (kind == PostCard::NOTICE)
    {
        noticeTitleBox.setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + FIELD_GAP;
        noticeBodyBox.setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + FIELD_GAP;
    }
    else if (kind == PostCard::LOST_FOUND)
    {
        y = layoutLostFoundSection(x, y, width);
    }

    shareButton.setBounds({ x, y, width, static_cast<float>(Theme::BUTTON_HEIGHT) });
    y += Theme::BUTTON_HEIGHT + Theme::SPACE_XL;
    scroll.setContentHeight(y - scroll.getContentTop());

    // ----- Input -----
    scroll.beginInput();
    for (int i = 0; i < KIND_COUNT; i++)
    {
        kindChips[i].update();
    }
    if (kind == PostCard::PHOTO || kind == PostCard::CAROUSEL)
    {
        choosePictureButton.update();
        if (kind == PostCard::PHOTO)
        {
            if (hasPicture)
            {
                cancelPictureButton.update();
            }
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
    else if (kind == PostCard::TEXT)
    {
        textBox.update();
    }
    else if (kind == PostCard::POLL)
    {
        questionBox.update();
        for (int i = 0; i < optionCount; i++)
        {
            optionBoxes[i].update();
        }
        addOptionButton.update();
        removeOptionButton.update();
    }
    else if (kind == PostCard::NOTICE)
    {
        noticeTitleBox.update();
        noticeBodyBox.update();
    }
    else if (kind == PostCard::LOST_FOUND)
    {
        lostFoundChips[0].update();
        lostFoundChips[1].update();
        itemBox.update();
        placeBox.update();
        captionBox.update();
    }
    shareButton.update();
    scroll.endInput();

    // ----- React -----
    for (int i = 0; i < KIND_COUNT; i++)
    {
        if (kindChips[i].wasClicked())
        {
            selectKind(i);
        }
    }
    if (choosePictureButton.wasClicked())
    {
        // Stage 2: pick the next sample picture. In Stage 3 this lists the
        // pictures in the app's image folder (resources/images/posts).
        pictureSeed = pictureSeed + 1;
        pictureName = "Sample picture " + std::to_string(pictureSeed % 5 + 1);
        if (kind == PostCard::CAROUSEL)
        {
            carouselCount++;
        }
        else
        {
            hasPicture = true;
        }
    }
    if (kind == PostCard::PHOTO && hasPicture && cancelPictureButton.wasClicked())
    {
        // Cancel costs nothing: the original picture was never changed (C3).
        hasPicture = false;
        selectFilter(PostCard::FILTER_NONE);
    }
    if (kind == PostCard::CAROUSEL && removeLastButton.wasClicked() && carouselCount > 0)
    {
        carouselCount--;
    }
    for (int i = 0; i < FILTER_COUNT; i++)
    {
        if (filterChips[i].wasClicked())
        {
            selectFilter(i);
        }
    }
    if (addOptionButton.wasClicked() && optionCount < PostCard::MAX_POLL_OPTIONS)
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
    if (shareButton.wasClicked())
    {
        share();
    }
}

void NewPostScreen::drawPictureSection() const
{
    const Theme& theme = Theme::current();
    Color textMuted = Widget::toRaylib(theme.getTextMuted());

    if (kind == PostCard::CAROUSEL)
    {
        // Five slots: filled ones show a picture, empty ones a dashed outline.
        float x = contentX;
        for (int i = 0; i < PostCard::MAX_PICTURES; i++)
        {
            Rectangle slot = { x + i * (THUMBNAIL_SIZE + 8.0f), thumbnailsY, THUMBNAIL_SIZE, THUMBNAIL_SIZE };
            if (i < carouselCount)
            {
                PostCard::drawPicture(slot, pictureSeed + i, PostCard::FILTER_NONE, 0.0f);
            }
            else
            {
                Widget::drawRoundedOutline(slot, 8.0f, 1.5f, Widget::toRaylib(theme.getBorder()));
                Icons::draw(Icons::PLUS, { slot.x + slot.width / 2.0f, slot.y + slot.height / 2.0f }, 20.0f, textMuted);
            }
        }
        Fonts::drawText(std::to_string(carouselCount) + " of 5 pictures", x,
                        thumbnailsY + THUMBNAIL_SIZE + 2.0f, Theme::FONT_CAPTION, textMuted);
        choosePictureButton.draw();
        removeLastButton.draw();
        return;
    }

    if (hasPicture)
    {
        // The preview with the current filter, inside a square crop frame.
        float strength = 0.0f;
        if (filter != PostCard::FILTER_NONE)
        {
            strength = strengthSlider.getValue();
        }
        PostCard::drawPicture(previewArea, pictureSeed, static_cast<PostCard::Filter>(filter), strength);

        Color frame = { 255, 255, 255, 220 };
        float corner = 22.0f;
        float px = previewArea.x;
        float py = previewArea.y;
        float size = previewArea.width;
        DrawRectangleLinesEx(previewArea, 1.0f, Color{ 255, 255, 255, 120 });
        DrawLineEx({ px, py }, { px + corner, py }, 3.0f, frame);
        DrawLineEx({ px, py }, { px, py + corner }, 3.0f, frame);
        DrawLineEx({ px + size, py }, { px + size - corner, py }, 3.0f, frame);
        DrawLineEx({ px + size, py }, { px + size, py + corner }, 3.0f, frame);
        DrawLineEx({ px, py + size }, { px + corner, py + size }, 3.0f, frame);
        DrawLineEx({ px, py + size }, { px, py + size - corner }, 3.0f, frame);
        DrawLineEx({ px + size, py + size }, { px + size - corner, py + size }, 3.0f, frame);
        DrawLineEx({ px + size, py + size }, { px + size, py + size - corner }, 3.0f, frame);

        Rectangle label = { px + 10.0f, py + 10.0f, Fonts::measureWidth(pictureName, Theme::FONT_CAPTION) + 16.0f, 22.0f };
        Widget::drawRoundedRect(label, 11.0f, Color{ 0, 0, 0, 120 });
        Fonts::drawTextCentred(pictureName, label, Theme::FONT_CAPTION, WHITE);
        cancelPictureButton.draw();
    }
    else
    {
        // No picture yet: a drop zone.
        Widget::drawRoundedRect(previewArea, static_cast<float>(Theme::RADIUS_CARD), Widget::toRaylib(theme.getSurface()));
        Widget::drawRoundedOutline(previewArea, static_cast<float>(Theme::RADIUS_CARD), 1.5f,
                                   Widget::toRaylib(theme.getBorder()));
        Vector2 centre = { previewArea.x + previewArea.width / 2.0f, previewArea.y + previewArea.height / 2.0f - 16.0f };
        Icons::draw(Icons::PLUS, centre, 40.0f, Widget::toRaylib(theme.getPrimary()));
        std::string hint = "Drop a PNG or JPG here";
        Fonts::drawText(hint, centre.x - Fonts::measureWidth(hint, Theme::FONT_BODY) / 2.0f, centre.y + 32.0f,
                        Theme::FONT_BODY, textMuted);
    }
    choosePictureButton.draw();

    drawSectionTitle("FILTERS", contentX, filterTitleY);
    for (int i = 0; i < FILTER_COUNT; i++)
    {
        filterChips[i].draw();
    }
    int percent = static_cast<int>(strengthSlider.getValue() * 100.0f + 0.5f);
    Fonts::drawText("Strength: " + std::to_string(percent) + "%", contentX, strengthLabelY, Theme::FONT_CAPTION + 1,
                    Widget::toRaylib(theme.getTextMain()));
    strengthSlider.draw();
}

void NewPostScreen::draw(Rectangle area) const
{
    (void)area;
    scroll.beginDraw();

    drawSectionTitle("KIND OF POST", contentX, kindTitleY);
    for (int i = 0; i < KIND_COUNT; i++)
    {
        kindChips[i].draw();
    }

    if (kind == PostCard::PHOTO || kind == PostCard::CAROUSEL)
    {
        drawSectionTitle("PICTURE", contentX, sectionTitleY);
        drawPictureSection();
        captionBox.draw();
    }
    else if (kind == PostCard::TEXT)
    {
        drawSectionTitle("MESSAGE", contentX, sectionTitleY);
        textBox.draw();
    }
    else if (kind == PostCard::POLL)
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
    else if (kind == PostCard::NOTICE)
    {
        drawSectionTitle("NOTICE (PINNED FOR EVERYONE)", contentX, sectionTitleY);
        noticeTitleBox.draw();
        noticeBodyBox.draw();
    }
    else if (kind == PostCard::LOST_FOUND)
    {
        drawSectionTitle("LOST OR FOUND ITEM", contentX, sectionTitleY);
        lostFoundChips[0].draw();
        lostFoundChips[1].draw();
        itemBox.draw();
        placeBox.draw();
        captionBox.draw();
    }

    shareButton.draw();

    scroll.endDraw();
    scroll.draw();
}
