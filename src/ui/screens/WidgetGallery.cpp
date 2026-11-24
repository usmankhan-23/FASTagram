#include "ui/screens/WidgetGallery.h"

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"

// Layout numbers used by the gallery (pixels).
static const float HEADER_HEIGHT = 56.0f;
static const float SECTION_TITLE_HEIGHT = 26.0f;
static const float SECTION_GAP = 28.0f;
static const float ROW_GAP = 12.0f;
static const float ICON_CELL_HEIGHT = 64.0f;

WidgetGallery::WidgetGallery()
    : primaryButton("Log in", Button::PRIMARY),
      secondaryButton("Follow", Button::SECONDARY),
      textButton("Forgot password?", Button::TEXT),
      dangerButton("Delete account", Button::DANGER),
      disabledButton("Disabled", Button::PRIMARY),
      gearButton("", Button::ICON),
      heartButton("", Button::ICON),
      iconTextButton("Message", Button::SECONDARY),
      usernameBox("Username"),
      passwordBox("Password"),
      captionBox("Write a caption..."),
      errorBox("Username"),
      largeAvatar("Ayesha Rehman"),
      mediumAvatar("Hamza Khan"),
      smallAvatar("Robotics Society"),
      openDialogButton("Open dialog", Button::SECONDARY),
      showToastButton("Show toast", Button::SECONDARY),
      contentX(0.0f), contentWidth(0.0f),
      buttonsTitleY(0.0f), chipsTitleY(0.0f), textBoxesTitleY(0.0f), controlsTitleY(0.0f),
      sliderLabelY(0.0f), avatarsTitleY(0.0f), iconsTitleY(0.0f), iconsTopY(0.0f),
      overlaysTitleY(0.0f), coloursTitleY(0.0f), swatchesY(0.0f), textTitleY(0.0f),
      textSamplesY(0.0f), statusY(0.0f),
      lastEvent("Nothing clicked yet")
{
    disabledButton.setEnabled(false);

    gearButton.setIcon(Icons::GEAR);
    gearButton.setTooltip("Settings");
    heartButton.setIcon(Icons::HEART);
    heartButton.setTooltip("Like");
    iconTextButton.setIcon(Icons::SEND);

    chips[0] = Button("Newest", Button::CHIP);
    chips[1] = Button("Most liked", Button::CHIP);
    chips[2] = Button("Following", Button::CHIP);
    chips[0].setSelected(true);

    passwordBox.setPasswordMode(true);
    captionBox.setMaxLength(200);
    captionBox.setShowCounter(true);
    errorBox.setText("ayesha");
    errorBox.setError("This username is already taken.");

    strengthSlider.setValue(0.5f);
    mediumAvatar.setClickable(true);
    mediumAvatar.setTooltip("Open profile");

    themeToggle.setOn(Theme::isDarkMode());
}

void WidgetGallery::selectChip(int index)
{
    // Exactly one chip is selected at a time (like a sort-order choice).
    for (int i = 0; i < 3; i++)
    {
        chips[i].setSelected(i == index);
    }
}

void WidgetGallery::layoutContent(Rectangle area)
{
    contentX = area.x + Theme::SPACE_L;
    contentWidth = area.width - Theme::SPACE_L * 2.0f;
    float x = contentX;
    float w = contentWidth;
    float half = (w - ROW_GAP) / 2.0f;
    float buttonHeight = static_cast<float>(Theme::BUTTON_HEIGHT);

    // "y" walks down the page; it starts at the top of the scrolled content.
    float y = scroll.getContentTop() + Theme::SPACE_L;

    // Buttons
    buttonsTitleY = y;
    y += SECTION_TITLE_HEIGHT;
    primaryButton.setBounds({ x, y, half, buttonHeight });
    secondaryButton.setBounds({ x + half + ROW_GAP, y, half, buttonHeight });
    y += buttonHeight + ROW_GAP;
    textButton.setBounds({ x, y, half, buttonHeight });
    dangerButton.setBounds({ x + half + ROW_GAP, y, half, buttonHeight });
    y += buttonHeight + ROW_GAP;
    disabledButton.setBounds({ x, y, half, buttonHeight });
    gearButton.setBounds({ x + half + ROW_GAP, y, buttonHeight, buttonHeight });
    heartButton.setBounds({ x + half + ROW_GAP + buttonHeight + 8.0f, y, buttonHeight, buttonHeight });
    y += buttonHeight + ROW_GAP;
    iconTextButton.setBounds({ x, y, half, buttonHeight });
    y += buttonHeight + SECTION_GAP;

    // Chips: each one is as wide as its text plus padding.
    chipsTitleY = y;
    y += SECTION_TITLE_HEIGHT;
    float chipX = x;
    for (int i = 0; i < 3; i++)
    {
        float chipWidth = Fonts::measureWidth(chips[i].getText(), Theme::FONT_CAPTION + 1) + 32.0f;
        chips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + SECTION_GAP;

    // Text boxes
    textBoxesTitleY = y;
    y += SECTION_TITLE_HEIGHT;
    usernameBox.setBounds({ x, y, w, 44.0f });
    y += 44.0f + ROW_GAP;
    passwordBox.setBounds({ x, y, w, 44.0f });
    y += 44.0f + ROW_GAP;
    captionBox.setBounds({ x, y, w, 44.0f });
    y += 44.0f + ROW_GAP;
    errorBox.setBounds({ x, y, w, 44.0f });
    y += 44.0f + 22.0f + SECTION_GAP;   // 22 = room for the red error line

    // Toggle and slider
    controlsTitleY = y;
    y += SECTION_TITLE_HEIGHT;
    privateToggle.setBounds({ x + w - 46.0f, y, 46.0f, 26.0f });
    y += 26.0f + Theme::SPACE_L;
    sliderLabelY = y;
    y += 24.0f;
    strengthSlider.setBounds({ x + 6.0f, y, w - 12.0f, 24.0f });
    y += 24.0f + SECTION_GAP;

    // Avatars (large, medium, small)
    avatarsTitleY = y;
    y += SECTION_TITLE_HEIGHT;
    float large = static_cast<float>(Theme::AVATAR_LARGE);
    float medium = static_cast<float>(Theme::AVATAR_MEDIUM);
    float small = static_cast<float>(Theme::AVATAR_SMALL);
    largeAvatar.setBounds({ x, y, large, large });
    mediumAvatar.setBounds({ x + large + Theme::SPACE_L, y + (large - medium) / 2.0f, medium, medium });
    smallAvatar.setBounds({ x + large + medium + Theme::SPACE_L * 2.0f, y + (large - small) / 2.0f,
                            small, small });
    y += large + SECTION_GAP;

    // Icons: 18 icons in a grid of 6 columns and 3 rows.
    iconsTitleY = y;
    y += SECTION_TITLE_HEIGHT;
    iconsTopY = y;
    y += ICON_CELL_HEIGHT * 3.0f + SECTION_GAP - ROW_GAP;

    // Dialog and toast
    overlaysTitleY = y;
    y += SECTION_TITLE_HEIGHT;
    openDialogButton.setBounds({ x, y, half, buttonHeight });
    showToastButton.setBounds({ x + half + ROW_GAP, y, half, buttonHeight });
    y += buttonHeight + SECTION_GAP;

    // Colour swatches
    coloursTitleY = y;
    y += SECTION_TITLE_HEIGHT;
    swatchesY = y;
    y += 40.0f + 20.0f + SECTION_GAP;

    // Text sizes
    textTitleY = y;
    y += SECTION_TITLE_HEIGHT;
    textSamplesY = y;
    y += 170.0f;

    statusY = y;
    y += 30.0f;

    // Tell the scroll view how tall everything is, so it knows how far it can scroll.
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);
}

void WidgetGallery::update(Rectangle area)
{
    themeToggle.setBounds({ area.x + area.width - Theme::SPACE_L - 46.0f,
                            area.y + (HEADER_HEIGHT - 26.0f) / 2.0f, 46.0f, 26.0f });
    scroll.setBounds({ area.x, area.y + HEADER_HEIGHT, area.width, area.height - HEADER_HEIGHT });
    modal.setBounds(area);
    toast.setBounds(area);

    // While the dialog is open, ONLY the dialog reacts to input.
    if (modal.isOpen())
    {
        layoutContent(area);
        modal.update();
        if (modal.wasConfirmed())
        {
            lastEvent = "Dialog: Delete confirmed";
            toast.show("Account deleted (demo only)");
        }
        if (modal.wasCancelled())
        {
            lastEvent = "Dialog: cancelled";
        }
        toast.update();
        return;
    }

    // Header: the theme switch. Changing the static Theme here changes the
    // colours of everything in the very next draw call.
    themeToggle.update();
    if (themeToggle.wasChanged())
    {
        Theme::setDarkMode(themeToggle.isOn());
        if (themeToggle.isOn())
        {
            lastEvent = "Theme: dark";
        }
        else
        {
            lastEvent = "Theme: light";
        }
    }

    // The toast is updated first; while the mouse is over its Undo action,
    // the content underneath is not updated (so one click does one thing).
    toast.update();
    if (toast.wasActionClicked())
    {
        lastEvent = "Toast: Undo clicked";
        toast.show("Post restored");
    }

    scroll.update();
    layoutContent(area);

    if (toast.isHovered())
    {
        return;
    }

    scroll.beginInput();

    primaryButton.update();
    secondaryButton.update();
    textButton.update();
    dangerButton.update();
    disabledButton.update();
    gearButton.update();
    heartButton.update();
    iconTextButton.update();
    for (int i = 0; i < 3; i++)
    {
        chips[i].update();
    }
    usernameBox.update();
    passwordBox.update();
    captionBox.update();
    errorBox.update();
    privateToggle.update();
    strengthSlider.update();
    largeAvatar.update();
    mediumAvatar.update();
    smallAvatar.update();
    openDialogButton.update();
    showToastButton.update();

    scroll.endInput();

    // React to what happened this frame.
    if (primaryButton.wasClicked())   { lastEvent = "Clicked: Log in"; }
    if (secondaryButton.wasClicked()) { lastEvent = "Clicked: Follow"; }
    if (textButton.wasClicked())      { lastEvent = "Clicked: Forgot password?"; }
    if (dangerButton.wasClicked())    { lastEvent = "Clicked: Delete account"; }
    if (gearButton.wasClicked())      { lastEvent = "Clicked: gear icon"; }
    if (iconTextButton.wasClicked())  { lastEvent = "Clicked: Message"; }
    if (mediumAvatar.wasClicked())    { lastEvent = "Clicked: avatar"; }

    if (heartButton.wasClicked())
    {
        heartButton.setSelected(!heartButton.isSelected());
        if (heartButton.isSelected())
        {
            lastEvent = "Heart: liked";
        }
        else
        {
            lastEvent = "Heart: unliked";
        }
    }

    for (int i = 0; i < 3; i++)
    {
        if (chips[i].wasClicked())
        {
            selectChip(i);
            lastEvent = "Chip: " + chips[i].getText();
        }
    }

    if (usernameBox.wasSubmitted())
    {
        lastEvent = "Enter in username box: " + usernameBox.getText();
    }
    if (privateToggle.wasChanged())
    {
        if (privateToggle.isOn())
        {
            lastEvent = "Private account: on";
        }
        else
        {
            lastEvent = "Private account: off";
        }
    }
    if (strengthSlider.wasChanged())
    {
        lastEvent = "Slider moved";
    }

    if (openDialogButton.wasClicked())
    {
        modal.open("Delete account?",
                   "This removes your profile, posts, comments and messages. It cannot be undone.",
                   "Delete", "Cancel", true);
    }
    if (showToastButton.wasClicked())
    {
        toast.show("Post deleted", "Undo", 5.0f);
        lastEvent = "Toast shown";
    }
}

void WidgetGallery::drawSectionTitle(const std::string& title, float y) const
{
    const Theme& theme = Theme::current();
    Fonts::drawText(title, contentX, y, Theme::FONT_CAPTION + 1,
                    Widget::toRaylib(theme.getTextMuted()), true);
}

void WidgetGallery::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());

    // ----- Header bar -----
    Rectangle header = { area.x, area.y, area.width, HEADER_HEIGHT };
    DrawRectangleRec(header, Widget::toRaylib(theme.getSurface()));
    DrawLineEx({ area.x, area.y + HEADER_HEIGHT }, { area.x + area.width, area.y + HEADER_HEIGHT },
               1.0f, Widget::toRaylib(theme.getBorder()));
    Fonts::drawText("Widget gallery", area.x + Theme::SPACE_L, area.y + 9.0f, Theme::FONT_TITLE,
                    textMain, true);
    Fonts::drawText("Temporary page - Stage 2A", area.x + Theme::SPACE_L, area.y + 34.0f,
                    Theme::FONT_CAPTION, textMuted);

    Rectangle toggleArea = themeToggle.getBounds();
    std::string darkLabel = "Dark theme";
    float labelWidth = Fonts::measureWidth(darkLabel, Theme::FONT_CAPTION + 1);
    Fonts::drawText(darkLabel, toggleArea.x - labelWidth - Theme::SPACE_S,
                    toggleArea.y + (toggleArea.height - Theme::FONT_CAPTION - 1) / 2.0f,
                    Theme::FONT_CAPTION + 1, textMain);
    themeToggle.draw();

    // ----- Scrolling content -----
    scroll.beginDraw();

    drawSectionTitle("BUTTONS", buttonsTitleY);
    primaryButton.draw();
    secondaryButton.draw();
    textButton.draw();
    dangerButton.draw();
    disabledButton.draw();
    gearButton.draw();
    heartButton.draw();
    iconTextButton.draw();

    drawSectionTitle("CHIPS", chipsTitleY);
    for (int i = 0; i < 3; i++)
    {
        chips[i].draw();
    }

    drawSectionTitle("TEXT BOXES", textBoxesTitleY);
    usernameBox.draw();
    passwordBox.draw();
    captionBox.draw();
    errorBox.draw();

    drawSectionTitle("TOGGLE AND SLIDER", controlsTitleY);
    Rectangle privateArea = privateToggle.getBounds();
    Fonts::drawText("Private account", contentX,
                    privateArea.y + (privateArea.height - Theme::FONT_BODY) / 2.0f,
                    Theme::FONT_BODY, textMain);
    privateToggle.draw();
    int percent = static_cast<int>(strengthSlider.getValue() * 100.0f + 0.5f);
    Fonts::drawText("Filter strength: " + std::to_string(percent) + "%", contentX, sliderLabelY,
                    Theme::FONT_BODY, textMain);
    strengthSlider.draw();

    drawSectionTitle("AVATARS", avatarsTitleY);
    largeAvatar.draw();
    mediumAvatar.draw();
    smallAvatar.draw();

    // Icons: draw all 18 in a grid, each with its name underneath.
    drawSectionTitle("ICONS (DRAWN IN CODE)", iconsTitleY);
    float cellWidth = contentWidth / 6.0f;
    for (int i = 0; i < Icons::COUNT; i++)
    {
        Icons::Type type = static_cast<Icons::Type>(i);
        int column = i % 6;
        int row = i / 6;
        float centreX = contentX + cellWidth * column + cellWidth / 2.0f;
        float centreY = iconsTopY + row * ICON_CELL_HEIGHT + 20.0f;
        Icons::draw(type, { centreX, centreY }, 26.0f, textMain);

        std::string name = Icons::getName(type);
        float nameWidth = Fonts::measureWidth(name, Theme::FONT_CAPTION);
        Fonts::drawText(name, centreX - nameWidth / 2.0f, centreY + 22.0f, Theme::FONT_CAPTION, textMuted);
    }

    drawSectionTitle("DIALOG AND TOAST", overlaysTitleY);
    openDialogButton.draw();
    showToastButton.draw();

    // Colour swatches of the current theme.
    drawSectionTitle("COLOURS", coloursTitleY);
    const int swatchCount = 7;
    ThemeColour swatchColours[swatchCount] = {
        theme.getBackground(), theme.getSurface(), theme.getPrimary(), theme.getPrimarySoft(),
        theme.getTextMain(), theme.getTextMuted(), theme.getDanger()
    };
    const char* swatchNames[swatchCount] = {
        "bg", "surface", "primary", "soft", "text", "muted", "danger"
    };
    float swatchGap = 8.0f;
    float swatchWidth = (contentWidth - swatchGap * (swatchCount - 1)) / swatchCount;
    for (int i = 0; i < swatchCount; i++)
    {
        Rectangle swatch = { contentX + i * (swatchWidth + swatchGap), swatchesY, swatchWidth, 40.0f };
        Widget::drawRoundedRect(swatch, 8.0f, Widget::toRaylib(swatchColours[i]));
        Widget::drawRoundedOutline(swatch, 8.0f, 1.0f, Widget::toRaylib(theme.getBorder()));
        Fonts::drawText(swatchNames[i], swatch.x, swatchesY + 44.0f, Theme::FONT_CAPTION, textMuted);
    }

    // Every text size of the design system.
    drawSectionTitle("TEXT", textTitleY);
    float textY = textSamplesY;
    Fonts::drawText("Heading 26", contentX, textY, Theme::FONT_HEADING, textMain, true);
    textY += Theme::FONT_HEADING + 10.0f;
    Fonts::drawText("Title 20", contentX, textY, Theme::FONT_TITLE, textMain, true);
    textY += Theme::FONT_TITLE + 10.0f;
    Fonts::drawText("Emphasis 16", contentX, textY, Theme::FONT_EMPHASIS, textMain, true);
    textY += Theme::FONT_EMPHASIS + 10.0f;
    Fonts::drawText("Body 15 - campus life, shared.", contentX, textY, Theme::FONT_BODY, textMain);
    textY += Theme::FONT_BODY + 10.0f;
    Fonts::drawText("Caption 12 - 2 min ago", contentX, textY, Theme::FONT_CAPTION, textMuted);
    textY += Theme::FONT_CAPTION + 14.0f;
    std::string fontStatus = "Font: built-in fallback";
    if (Fonts::isUsingInter())
    {
        fontStatus = "Font: Inter (Regular + SemiBold)";
    }
    Fonts::drawText(fontStatus, contentX, textY, Theme::FONT_CAPTION, Widget::toRaylib(theme.getPrimary()));

    Fonts::drawText("Last action: " + lastEvent, contentX, statusY, Theme::FONT_CAPTION + 1,
                    Widget::toRaylib(theme.getPrimary()), true);

    scroll.endDraw();
    scroll.draw();

    // Overlays are drawn last so they appear above everything.
    toast.draw();
    modal.draw();
}
