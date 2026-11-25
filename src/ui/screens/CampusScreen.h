#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// CampusScreen (screen 10) - the campus board, opened from the pinned
// notice on Home.
//   - Notices (feature X2): every notice, newest first, from the PostManager.
//   - Lost & Found (feature X4): items with a status that moves from Open to
//     Claimed - only through the post's own claim() step, and only the
//     person who posted the item may claim it (the post checks this).
//   - A link to the study groups (feature X6).
// New notices and lost-and-found items are created on the New post tab.
// The Events column belongs to an optional feature (X3) and is left out.
class CampusScreen : public Screen
{
public:
    explicit CampusScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();
    void layoutAll(Rectangle area);

    ScrollView scroll;
    Button sectionChips[2];
    int section;               // 0 = Notices, 1 = Lost & Found
    Button studyGroupsRow;

    std::vector<PostCard> notices;
    std::vector<PostCard> items;
    std::vector<Button> claimButtons;   // one per item

    float chipsY;
};
