#pragma once

#include <string>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ChoiceChips.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// EventFormScreen - create a campus event, or (organiser) change one:
// title, venue, start and end time, how many places, category and details.
// The EventManager checks every rule; a problem is shown under the form.
class EventFormScreen : public Screen
{
public:
    // eventPostId = -1 to create a new event.
    EventFormScreen(ScreenManager& screenManager, int eventPostId);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void submit();

    int postId;
    ScrollView scroll;
    TextBox titleBox;
    TextBox venueBox;
    TextBox startBox;
    TextBox endBox;
    TextBox capacityBox;
    TextBox detailsBox;
    ChoiceChips categoryChips;
    Button submitButton;
    std::string problem;
    float labelsY[7];
};
