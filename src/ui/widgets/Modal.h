#pragma once

#include <string>

#include "ui/widgets/Button.h"
#include "ui/widgets/Widget.h"

// Modal is the "Are you sure?" dialog (feature T4). The whole program will
// share ONE Modal, so every confirmation looks and behaves the same.
//
// When it opens, the dark layer fades in and the card grows into place
// (about 0.2 s). While it is open it covers the screen with that layer, and
// the owner (the screen manager) stops updating everything underneath, so
// only the dialog can be used.
//
// Usage:
//   modal.open("Delete account?", "This cannot be undone.", "Delete", "Cancel", true);
//   ... every frame: modal.setBounds(column); modal.update();
//   if (modal.wasConfirmed()) { ... }
//
// OOP concept - COMPOSITION: a Modal "has" two Buttons. They are normal
// member objects, created and destroyed together with the Modal.
class Modal : public Widget
{
public:
    Modal();

    // "dangerous" = the confirm button is red (for deleting things).
    void open(const std::string& titleText, const std::string& messageText,
              const std::string& confirmText, const std::string& cancelText,
              bool dangerous);
    void close();
    bool isOpen() const;

    // Each is true only during the frame in which the user answered.
    bool wasConfirmed() const;
    bool wasCancelled() const;

    // The Modal's bounds are the area to centre the dialog in (the app column).
    void update() override;
    void draw() const override;

private:
    // The white card in the middle, worked out from the bounds.
    Rectangle getCardRect() const;

    std::string title;
    std::string message;
    Button confirmButton;
    Button cancelButton;
    bool openNow;
    bool confirmed;
    bool cancelled;
    float openSeconds;   // time since open(): drives the dim + scale-in motion
};
