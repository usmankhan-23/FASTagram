#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ChoiceChips.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// EventsScreen - Campus Events: discover events by time (upcoming, this
// week, ones you joined, your own, past) and category, search them, and
// create a new one. A row opens the EventDetailScreen. The list comes from
// the EventManager (which asks the VisibilityRule for every event).
class EventsScreen : public Screen
{
public:
    explicit EventsScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

    // A small calendar block ("12" over "MAR") used by event rows.
    static void drawDateBadge(Rectangle area, const Time& when, bool faded);

private:
    void refresh();

    ScrollView scroll;
    TextBox searchBox;
    ChoiceChips whenChips;
    ChoiceChips categoryChips;
    DynamicArray<int> eventIds;
    DynamicArray<Button> rows;
    std::string lastSearch;
    float listTop;
};
