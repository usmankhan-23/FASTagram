#pragma once

#include <string>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ChoiceChips.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// StudyRoomFormScreen - create a study room, or (owner only) change its
// subject, course code, size and whether anyone may join. The name and
// description of an existing room belong to its study group (X6) and are
// not changed here. The StudyRoomManager checks every rule.
class StudyRoomFormScreen : public Screen
{
public:
    // groupId = -1 to create a new room.
    StudyRoomFormScreen(ScreenManager& screenManager, int groupId);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void submit();

    int groupId;
    ScrollView scroll;
    TextBox nameBox;
    TextBox descriptionBox;
    TextBox subjectBox;
    TextBox courseBox;
    TextBox sizeBox;
    ChoiceChips accessChips;   // 0 = open, 1 = invite only
    Button submitButton;
    std::string problem;
    float labelsY[6];
};
