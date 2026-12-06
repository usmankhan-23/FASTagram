#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "raylib.h"
#include "ui/widgets/Widget.h"

// BarChart - a small vertical bar chart drawn with raylib (no chart
// library): ONE series, e.g. "views per day" on the Insights screen.
//
// - The tallest bar sets the scale; a thin baseline and one faint middle
//   line (with its value) help reading. Bars have rounded tops and a small
//   gap between them.
// - Hovering a bar shows its exact value and label in a small tooltip, and
//   the bar is highlighted (the same per-bar hover the rest of the app uses
//   through the Widget base).
// - Only some day labels are printed under the bars when there are many
//   (every 7th of 28), so they never overlap.
// - With no data (every value 0) it says so instead of drawing flat bars.
//
// The chart COPIES the numbers it is given (setData), so it never points
// into a report that may be gone.
class BarChart : public Widget
{
public:
    BarChart();

    // values[i] belongs to labels[i]; unit is used in the tooltip
    // ("12 views"). The two lists must have the same length.
    void setData(const DynamicArray<int>& values, const DynamicArray<std::string>& labels,
                 const std::string& unitSingular, const std::string& unitPlural);
    void setColour(Color colour);
    void setEmptyText(const std::string& text);

    void update() override;
    void draw() const override;

private:
    Rectangle getPlotArea() const;
    Rectangle getBarRect(std::size_t index) const;
    int getMaxValue() const;

    DynamicArray<int> values;
    DynamicArray<std::string> labels;
    std::string unitOne;
    std::string unitMany;
    std::string emptyText;
    Color barColour;
    int hoveredBar;   // -1 = none
};
