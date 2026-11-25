#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// SignUpScreen - the "Create an account" form (features A1, A3 and X1),
// opened from the Login screen and closed with the back arrow or Esc.
//
// - Account type: Student, Faculty or Society (feature A3). Admin accounts
//   are not created through sign-up; they come with the sample data.
// - Username, display name and password (feature A1).
// - Roll number, only for Student accounts, in the campus format set by the
//   instructor, e.g. i26-1234 (feature X1).
//
// The rules (password length, username already taken, roll-number format
// and duplicates) belong to the Account and RollNumber classes and the
// UserManager, so no screen can create an invalid account. The form only
// shows each ValidationException message under the box it belongs to.
class SignUpScreen : public Screen
{
public:
    explicit SignUpScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int TYPE_COUNT = 3;

    void layout(Rectangle area);
    void selectType(int index);
    bool isStudentSelected() const;
    void tryCreateAccount();

    ScrollView scroll;
    Button typeChips[TYPE_COUNT];
    int selectedType;
    TextBox usernameBox;
    TextBox displayNameBox;
    TextBox passwordBox;
    TextBox rollNumberBox;
    Button createButton;
    Button logInLink;

    // Positions worked out in layout() and used by draw().
    float contentX;
    float headingY;
    float typeTitleY;
    float detailsTitleY;
    float rollHintY;
};
