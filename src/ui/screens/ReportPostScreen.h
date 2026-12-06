#pragma once

#include <string>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ChoiceChips.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// ReportPostScreen - report a post to the moderators: a reason and an
// optional note. Reports are private (the author never learns who reported).
// Three reports from different people hide an ANONYMOUS post until an admin
// reviews it. The ModerationManager checks every rule.
class ReportPostScreen : public Screen
{
public:
    ReportPostScreen(ScreenManager& screenManager, int postId);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    int postId;
    ScrollView scroll;
    ChoiceChips reasonChips;
    TextBox noteBox;
    Button sendButton;
    std::string problem;
    float introY;
    float reasonTitleY;
    float noteTitleY;
};
