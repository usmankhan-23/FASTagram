#pragma once

#include <string>

#include "ui/widgets/Widget.h"

// Avatar shows a person (or society) as a circle: their profile picture if
// they chose one (A4), otherwise their initials, e.g. "Ayesha Rehman" -> "AR".
//
// Its size comes from its bounds (use Theme::AVATAR_SMALL / MEDIUM / LARGE).
// An avatar can be made clickable (for example to open a profile).
class Avatar : public Widget
{
public:
    Avatar();
    explicit Avatar(const std::string& personName);

    void setName(const std::string& personName);
    std::string getName() const;
    void setImage(const std::string& imageName);   // "" = initials

    void setClickable(bool isClickable);

    void draw() const override;

protected:
    // Only show the hand cursor if the avatar can actually be clicked.
    int getHoverCursor() const override;

private:
    // "Ayesha Rehman" -> "AR", "hamza" -> "H".
    std::string getInitials() const;

    std::string name;
    std::string image;
    bool clickable;
};
