#pragma once

#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// SocietyScreen (screen 12) - a Society account's page (feature X5).
//   - Join / Leave: the society holds member IDs, not copies of the members
//     (aggregation), so joining only adds your ID to its list.
//   - Members opens the people list (the same PeopleListScreen class).
//   - The committee and the society's own posts.
// The "Next event" card belongs to the optional Events feature (X3) and is left out.
class SocietyScreen : public Screen
{
public:
    SocietyScreen(ScreenManager& screenManager, int societyPerson);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int COMMITTEE_SIZE = 3;

    int society;
    ScrollView scroll;
    Avatar avatar;
    Button joinButton;
    Button membersButton;
    std::vector<PostCard> posts;

    float headerY;
    float committeeTitleY;
    float postsTitleY;
};
