#pragma once

#include <string>

#include "ui/widgets/Widget.h"

// Toast is a short message that appears near the bottom for a few seconds,
// e.g. "Saved" or "Post deleted - Undo" (features T4 and I7). Like Modal,
// the whole program will share ONE Toast.
//
// It can have an action (such as "Undo"). Only the action text is clickable:
// hitTest() is overridden so the Widget base class reports a click only when
// the action text is clicked - POLYMORPHISM in action.
//
// The Toast's bounds are the area it belongs to (the app column); it places
// itself at the bottom of that area.
class Toast : public Widget
{
public:
    Toast();

    // Shows a message for "seconds" seconds. actionText can be empty.
    void show(const std::string& messageText, const std::string& actionText = "",
              float seconds = 3.0f);
    void hide();
    bool isShowing() const;

    // True during the frame in which the action (e.g. "Undo") was clicked.
    bool wasActionClicked() const;

    bool hitTest(Vector2 point) const override;
    void update() override;
    void draw() const override;

private:
    Rectangle getBoxRect() const;      // the dark pill holding the message
    Rectangle getActionRect() const;   // the clickable action text inside it
    float getOpacity() const;          // fades in and out

    std::string message;
    std::string action;
    float secondsLeft;
    float totalSeconds;
    bool showing;
};
