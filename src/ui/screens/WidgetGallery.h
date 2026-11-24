#pragma once

#include <string>

#include "raylib.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Modal.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Slider.h"
#include "ui/widgets/TextBox.h"
#include "ui/widgets/Toast.h"
#include "ui/widgets/Toggle.h"

// TEMPORARY (Stage 2, part 2A only): a page that shows every widget, icon,
// colour and text size of the design system, so they can be checked in both
// the light and the dark theme. It is removed in part 2B, when the real
// Screen classes and the ScreenManager take over.
class WidgetGallery
{
public:
    WidgetGallery();

    // "area" is the centred app column.
    void update(Rectangle area);
    void draw(Rectangle area) const;

private:
    // Works out where every widget goes this frame (depends on the scroll position).
    void layoutContent(Rectangle area);
    void drawSectionTitle(const std::string& title, float y) const;
    void selectChip(int index);

    // Header
    Toggle themeToggle;

    // Content
    ScrollView scroll;
    Button primaryButton;
    Button secondaryButton;
    Button textButton;
    Button dangerButton;
    Button disabledButton;
    Button gearButton;
    Button heartButton;
    Button iconTextButton;
    Button chips[3];
    TextBox usernameBox;
    TextBox passwordBox;
    TextBox captionBox;
    TextBox errorBox;
    Toggle privateToggle;
    Slider strengthSlider;
    Avatar largeAvatar;
    Avatar mediumAvatar;
    Avatar smallAvatar;
    Button openDialogButton;
    Button showToastButton;

    // Shared overlays (in 2B these move to the ScreenManager)
    Modal modal;
    Toast toast;

    // Positions worked out by layoutContent() and used by draw().
    float contentX;
    float contentWidth;
    float buttonsTitleY;
    float chipsTitleY;
    float textBoxesTitleY;
    float controlsTitleY;
    float sliderLabelY;
    float avatarsTitleY;
    float iconsTitleY;
    float iconsTopY;
    float overlaysTitleY;
    float coloursTitleY;
    float swatchesY;
    float textTitleY;
    float textSamplesY;
    float statusY;

    std::string lastEvent;   // shown at the bottom, to see that clicks work
};
