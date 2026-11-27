#pragma once

#include <string>

#include "ui/widgets/AnimatedValue.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/Widget.h"

// Button is a clickable control. One class covers every button in the app;
// its Style decides how it looks:
//   PRIMARY   - filled pill, white on dark / black on light ("Log in", "Share")
//   SECONDARY - outlined pill ("Follow", "Edit profile")
//   TEXT      - just text ("Forgot password?", "Mark all")
//   DANGER    - filled pink ("Delete account")
//   CHIP      - small pill that can be selected ("Newest", "#exams")
//   ICON      - only an icon, no text (gear, back arrow, heart)
//   DANGER_TEXT - like TEXT, but pink (e.g. "Delete post" in a menu)
//
// Usage each frame:  button.setBounds(...); button.update();
//                    if (button.wasClicked()) { ... }    button.draw();
//
// INHERITANCE: Button "is a" Widget, so hover, click detection, the hand
// cursor and tooltips all come from the Widget base class.
//
// MOTION: two AnimatedValues make the button feel alive - it brightens
// smoothly while hovered and shrinks to 97% while pressed. Only the DRAWING
// is scaled: the click area (bounds) never changes, so clicks work exactly
// as before.
class Button : public Widget
{
public:
    enum Style { PRIMARY, SECONDARY, TEXT, DANGER, CHIP, ICON, DANGER_TEXT };

    Button();
    Button(const std::string& buttonText, Style buttonStyle);

    void setText(const std::string& newText);
    std::string getText() const;

    void setStyle(Style newStyle);

    // Adds an icon (drawn left of the text, or alone for the ICON style).
    void setIcon(Icons::Type iconType);

    // Chips and icon buttons can be "selected" (for example the chosen
    // sort order, or a liked heart).
    void setSelected(bool isSelected);
    bool isSelected() const;

    void update() override;      // Widget::update() plus the hover/press motion
    void draw() const override;

private:
    std::string text;
    Style style;
    bool hasIcon;
    Icons::Type icon;
    bool selected;

    AnimatedValue hoverAmount;   // 0 = not hovered, 1 = hovered (fades between)
    AnimatedValue pressScale;    // 1.0 normally, 0.97 while pressed
};
