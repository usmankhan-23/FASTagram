#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// CampusScreen (screen 10) - the campus board, opened from the pinned
// notice on Home.
//   - Notices (feature X2): every notice, pinned for all accounts.
//   - Lost & Found (feature X4): items with a status that moves from Open to
//     Claimed - only through the "Mark claimed" step, and only the person
//     who posted the item may claim it.
//   - A link to the study groups (feature X6).
// The Events column belongs to an optional feature (X3) and is left out.
class CampusScreen : public Screen
{
public:
    explicit CampusScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void addLostFoundItem(const std::string& item, const std::string& place, const std::string& lostOrFound,
                          const std::string& status, int owner, const std::string& time);

    ScrollView scroll;
    Button sectionChips[2];
    int section;               // 0 = Notices, 1 = Lost & Found
    Button studyGroupsRow;

    std::vector<PostCard> notices;

    // Lost & Found items: one card each, plus who posted it and its status.
    std::vector<PostCard> items;
    std::vector<int> itemOwners;
    std::vector<std::string> itemStatus;
    std::vector<Button> claimButtons;

    float chipsY;
};
