#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/widgets/Widget.h"

// StoryRow is the horizontal row of story circles at the top of Home
// (feature S1). The first circle is always "Your story"; the others are the
// people you follow who have an active story.
//
// - A colourful ring = there is a story you have not seen yet; a thin grey
//   ring = you have seen them all (the ring rule comes from the
//   StoryManager, the row only draws it).
// - The row scrolls sideways (horizontal wheel / Shift + wheel, or drag)
//   when there are more circles than fit.
// - It only DRAWS data the screen gives it (names, pictures, flags by
//   value) and reports clicks; it never touches a manager itself.
//
// INHERITANCE: a Widget, so hover, the hand cursor and tooltips are shared.
class StoryRow : public Widget
{
public:
    static const int ROW_HEIGHT = 98;

    StoryRow();

    // Replaces the circles. Entry 0 must be the viewer ("Your story").
    void clear();
    void addEntry(int accountId, const std::string& name, const std::string& avatarImage, bool hasStory,
                  bool unseen);

    // The visible part of the screen around the row (e.g. a ScrollView's
    // bounds). draw() clips to it, and turns clipping OFF at the end - a
    // ScrollView owner must call its beginDraw() again afterwards.
    void setClipArea(Rectangle area);

    void update() override;
    void draw() const override;

    // Results of the last update():
    int getClickedAccount() const;   // -1 = none
    bool wasAddClicked() const;      // the "+" on your own circle (or your circle with no story)

private:
    Rectangle circleRect(std::size_t index) const;
    Rectangle addBadgeRect() const;
    float getContentWidth() const;
    void limitOffset();

    DynamicArray<int> accountIds;
    DynamicArray<std::string> names;
    DynamicArray<std::string> avatars;
    DynamicArray<bool> hasStory;
    DynamicArray<bool> unseen;

    float offset;          // how far the row is scrolled sideways
    bool dragging;
    float dragStartX;
    float dragStartOffset;
    bool dragMoved;        // a drag is not a click
    int hoveredIndex;
    int clickedAccount;
    bool addClicked;
    float ringTurn;        // slowly turns the unseen rings' colours
    Rectangle clipArea;
    bool hasClipArea;
};
