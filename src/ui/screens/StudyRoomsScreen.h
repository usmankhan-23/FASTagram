#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// StudyRoomsScreen - the Study Rooms home: your rooms, your next study
// sessions (from every room you are in), and open rooms to discover and join
// (search by name, subject or course code). "Create" opens the room form.
// A room opens the StudyRoomScreen. Only Ids are kept; the StudyRoomManager
// is asked again when drawing.
class StudyRoomsScreen : public Screen
{
public:
    explicit StudyRoomsScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();
    void drawRoomRow(Rectangle row, int groupId, bool showMembership) const;

    ScrollView scroll;
    TextBox searchBox;
    std::string lastSearch;

    DynamicArray<int> myRoomIds;
    DynamicArray<Button> myRoomRows;
    DynamicArray<int> sessionIds;
    DynamicArray<Button> sessionRows;
    DynamicArray<int> discoverIds;
    DynamicArray<Button> discoverRows;
    DynamicArray<Button> joinButtons;

    float myTitleY;
    float sessionsTitleY;
    float discoverTitleY;
};
