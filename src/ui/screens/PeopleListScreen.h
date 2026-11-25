#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// PeopleListScreen - a searchable list of people with Follow buttons
// (feature R3). The SAME class is used for "Followers", "Following" and a
// society's "Members": one class, several instances, no duplicated code.
// It receives account IDS (never copies of accounts). The search uses the
// SearchEngine's matching rule (Q1), and blocked accounts are left out (R4).
// Clicking a person opens their profile.
class PeopleListScreen : public Screen
{
public:
    PeopleListScreen(ScreenManager& screenManager, const std::string& listTitle,
                     const std::vector<int>& peopleToShow);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    bool matchesSearch(int accountId) const;

    std::string title;
    std::vector<int> people;
    std::vector<int> shown;          // the people matching the search
    TextBox searchBox;
    ScrollView scroll;
    std::vector<Button> rows;        // one per person in "people"
    std::vector<Button> followButtons;
};
