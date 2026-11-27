#pragma once

#include <string>

#include "ui/widgets/AnimatedValue.h"
#include "ui/widgets/Widget.h"

// TextBox is a one-line text input (username, password, search, caption...).
// Look: a soft rounded field; when it gets the keyboard its outline fades
// from the quiet border colour to the text colour (focusAmount).
//
// - Click it to give it the keyboard ("focus"); click elsewhere to leave it.
// - Typing adds characters, Backspace removes one, Ctrl+V pastes.
// - A maximum length can be set; the optional counter shows e.g. "12/200".
// - Password mode shows '*' instead of the real characters.
// - An error message can be shown in red underneath (for form checks).
//
// The TextBox only collects text. It does NOT decide whether the text is
// valid: that is the job of the model classes (for example the Account
// class checks usernames). A screen passes their answer back
// with setError().
class TextBox : public Widget
{
public:
    TextBox();
    explicit TextBox(const std::string& placeholderText);

    void setText(const std::string& newText);
    std::string getText() const;

    void setPlaceholder(const std::string& newPlaceholder);
    void setMaxLength(int maxCharacters);
    void setPasswordMode(bool isPassword);
    void setShowCounter(bool show);

    // An empty message removes the error.
    void setError(const std::string& message);
    bool hasError() const;

    void setFocused(bool isFocused);
    bool isFocused() const;

    // True during the frame in which Enter was pressed while focused.
    bool wasSubmitted() const;

    void update() override;
    void draw() const override;

protected:
    // Show the text cursor (I-beam) instead of the hand.
    int getHoverCursor() const override;

private:
    std::string text;
    std::string placeholder;
    std::string errorMessage;
    int maxLength;
    bool passwordMode;
    bool showCounter;
    bool focused;
    bool submitted;
    float blinkTimer;    // makes the typing cursor blink
    AnimatedValue focusAmount;   // 0 = not focused, 1 = focused (fades between)
};
