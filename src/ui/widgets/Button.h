#pragma once

#include <string>

#include "ui/widgets/Icons.h"
#include "ui/widgets/Widget.h"

// Button is a clickable control. One class covers every button in the app;
// its Style decides how it looks:
//   PRIMARY   - filled deep green ("Log in", "Share")
//   SECONDARY - green outline ("Follow", "Edit profile")
//   TEXT      - just green text ("Forgot password?", "Mark all")
//   DANGER    - filled red ("Delete account")
//   CHIP      - small pill that can be selected ("Newest", "#exams")
//   ICON      - only an icon, no text (gear, back arrow, heart)
//
// Usage each frame:  button.setBounds(...); button.update();
//                    if (button.wasClicked()) { ... }    button.draw();
//
// INHERITANCE: Button "is a" Widget, so hover, click detection, the hand
// cursor and tooltips all come from the Widget base class.
class Button : public Widget
{
public:
    enum Style { PRIMARY, SECONDARY, TEXT, DANGER, CHIP, ICON };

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

    void draw() const override;

private:
    std::string text;
    Style style;
    bool hasIcon;
    Icons::Type icon;
    bool selected;
};
