#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Widget.h"

// ChoiceChips - a row of chips where exactly ONE is selected (like radio
// buttons), used for categories and filters ("All", "Books", ...). The row
// wraps onto more lines when the chips do not fit.
//
// COMPOSITION: the widget owns its Buttons (by value) and keeps the
// "only one selected" rule itself, so a screen just asks getSelected().
class ChoiceChips : public Widget
{
public:
    ChoiceChips();

    void addOption(const std::string& label);
    int countOptions() const;
    void setSelected(int index);
    int getSelected() const;
    std::string getSelectedLabel() const;

    // Places the chips from (x, y) inside "width" and returns the height used.
    float layoutChips(float x, float y, float width);

    void update() override;
    void draw() const override;
    bool wasChanged() const;   // the selection changed this frame

private:
    DynamicArray<Button> chips;
    int selected;
    bool changed;
};
