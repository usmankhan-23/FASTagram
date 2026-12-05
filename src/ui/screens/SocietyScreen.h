#pragma once

#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// SocietyScreen (screen 12) - a Society account's page (feature X5).
//   - Join / Leave: the society's member list (a Group in the GroupManager)
//     holds member IDs, not copies of the members (AGGREGATION), so joining
//     only adds your Id to its list. Stored in groups.dat.
//   - Members opens the people list (the same PeopleListScreen class).
//   - A few members are shown, then the posts the society made as itself.
// The "Next event" card belongs to the optional Events feature (X3) and is left out.
class SocietyScreen : public Screen
{
public:
    SocietyScreen(ScreenManager& screenManager, int societyAccountId);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int MEMBERS_SHOWN = 3;

    void refresh();
    void layoutAll(Rectangle area);

    int societyId;
    ScrollView scroll;
    Avatar avatar;
    Button joinButton;
    Button membersButton;

    // X3: the society's next event (opens the event post), if it has one.
    Button nextEventRow;
    int nextEventId;             // -1 = no upcoming event
    std::string nextEventTitle;
    std::string nextEventLine;   // date, time and venue
    int nextEventGoing;
    float nextEventTitleY;
    DynamicArray<PostCard> posts;
    DynamicArray<int> memberIds;

    float headerY;
    float membersTitleY;
    float postsTitleY;
};
