#pragma once

#include <string>
#include "core/DynamicArray.h"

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
//   - Events (feature X3): upcoming events first (soonest first), then the
//     ones that have started. Going / Maybe / Can't go can be answered here.
//   - A link to the study groups (feature X6).
// New notices, events and lost-and-found items are created on the New post tab.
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
    void drawSmallEmpty(Icons::Type icon, const std::string& text, float x, float y) const;

    ScrollView scroll;
    static const int SECTION_COUNT = 3;
    static const int NOTICES = 0;
    static const int EVENTS = 1;       // X3
    static const int LOST_FOUND = 2;

    Button sectionChips[SECTION_COUNT];
    int section;               // NOTICES, EVENTS or LOST_FOUND
    Button studyGroupsRow;

    DynamicArray<PostCard> notices;
    DynamicArray<PostCard> events;       // X3
    DynamicArray<PostCard> items;
    DynamicArray<Button> claimButtons;   // one per item

    float chipsY;
};
