#include "ui/widgets/BarChart.h"

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"

static const float LABEL_HEIGHT = 18.0f;   // the day numbers under the bars
static const float TOP_SPACE = 14.0f;      // room for the middle-line value
static const float BAR_GAP = 2.0f;
static const float BAR_RADIUS = 4.0f;

BarChart::BarChart()
    : unitOne("item"),
      unitMany("items"),
      emptyText("Nothing recorded yet"),
      barColour(BLUE),
      hoveredBar(-1)
{
}

void BarChart::setData(const DynamicArray<int>& newValues, const DynamicArray<std::string>& newLabels,
                       const std::string& unitSingular, const std::string& unitPlural)
{
    values = newValues;
    labels = newLabels;
    while (labels.size() < values.size())
    {
        labels.push_back("");   // a missing label never breaks drawing
    }
    unitOne = unitSingular;
    unitMany = unitPlural;
}

void BarChart::setColour(Color colour)
{
    barColour = colour;
}

void BarChart::setEmptyText(const std::string& text)
{
    emptyText = text;
}

int BarChart::getMaxValue() const
{
    int largest = 0;
    for (std::size_t i = 0; i < values.size(); i++)
    {
        if (values[i] > largest)
        {
            largest = values[i];
        }
    }
    return largest;
}

Rectangle BarChart::getPlotArea() const
{
    return { bounds.x, bounds.y + TOP_SPACE, bounds.width, bounds.height - TOP_SPACE - LABEL_HEIGHT };
}

Rectangle BarChart::getBarRect(std::size_t index) const
{
    Rectangle plot = getPlotArea();
    float slot = plot.width / static_cast<float>(values.size());
    int largest = getMaxValue();
    float height = largest == 0 ? 0.0f : plot.height * values[index] / static_cast<float>(largest);
    if (values[index] > 0 && height < 3.0f)
    {
        height = 3.0f;   // a small value stays visible
    }
    return { plot.x + slot * index + BAR_GAP / 2.0f, plot.y + plot.height - height, slot - BAR_GAP, height };
}

void BarChart::update()
{
    Widget::update();
    hoveredBar = -1;
    if (!hovered || values.empty())
    {
        return;
    }
    // The hit target is the whole column (bar and the space above it), wider
    // and taller than the bar itself, so small bars are easy to point at.
    Rectangle plot = getPlotArea();
    float slot = plot.width / static_cast<float>(values.size());
    int column = static_cast<int>((GetMousePosition().x - plot.x) / slot);
    if (column >= 0 && column < static_cast<int>(values.size()))
    {
        hoveredBar = column;
    }
}

void BarChart::draw() const
{
    const Theme& theme = Theme::current();
    Color muted = toRaylib(theme.getTextMuted());
    Color faint = toRaylib(theme.getHairline());
    Rectangle plot = getPlotArea();
    int largest = getMaxValue();

    if (values.empty() || largest == 0)
    {
        DrawLineEx({ plot.x, plot.y + plot.height }, { plot.x + plot.width, plot.y + plot.height }, 1.0f, faint);
        Fonts::drawTextCentred(emptyText, plot, Theme::FONT_META, muted);
        return;
    }

    // Recessive guides: the baseline and one middle line with its value.
    float middleY = plot.y + plot.height / 2.0f;
    DrawLineEx({ plot.x, middleY }, { plot.x + plot.width, middleY }, 1.0f, UiDraw::fade(faint, 0.6f));
    std::string middleText = std::to_string((largest + 1) / 2);
    Fonts::drawText(middleText, plot.x, middleY - 15.0f, Theme::FONT_FINE, muted);
    Fonts::drawText(std::to_string(largest), plot.x, plot.y - TOP_SPACE, Theme::FONT_FINE, muted);

    // Labels: every one when there is room, otherwise every 7th (counted
    // from the LAST bar, so "today" is always labelled).
    std::size_t step = values.size() > 10 ? 7 : 1;
    for (std::size_t i = 0; i < values.size(); i++)
    {
        Rectangle bar = getBarRect(i);
        Color colour = barColour;
        if (hoveredBar != -1 && static_cast<int>(i) != hoveredBar)
        {
            colour = UiDraw::fade(barColour, 0.45f);   // the hovered bar stands out
        }
        if (bar.height > 0.0f)
        {
            // Rounded TOP only: a rounded rectangle plus a square bottom half.
            float radius = bar.height < BAR_RADIUS * 2.0f ? bar.height / 2.0f : BAR_RADIUS;
            if (bar.width < radius * 2.0f)
            {
                radius = bar.width / 2.0f;
            }
            drawRoundedRect(bar, radius, colour);
            DrawRectangleRec({ bar.x, bar.y + bar.height / 2.0f, bar.width, bar.height / 2.0f }, colour);
        }
        if ((values.size() - 1 - i) % step == 0)
        {
            Rectangle labelArea = { plot.x + (plot.width / values.size()) * i - 8.0f, plot.y + plot.height + 3.0f,
                                    plot.width / values.size() + 16.0f, LABEL_HEIGHT - 3.0f };
            Fonts::drawTextCentred(labels[i], labelArea, Theme::FONT_FINE, muted);
        }
    }
    DrawLineEx({ plot.x, plot.y + plot.height }, { plot.x + plot.width, plot.y + plot.height }, 1.0f, faint);

    // The tooltip for the hovered bar, kept inside the chart.
    if (hoveredBar != -1)
    {
        int value = values[static_cast<std::size_t>(hoveredBar)];
        std::string text = std::to_string(value) + " " + (value == 1 ? unitOne : unitMany);
        if (!labels[static_cast<std::size_t>(hoveredBar)].empty())
        {
            text += " - day " + labels[static_cast<std::size_t>(hoveredBar)];
        }
        float width = Fonts::measureWidth(text, Theme::FONT_META) + 16.0f;
        Rectangle bar = getBarRect(static_cast<std::size_t>(hoveredBar));
        float x = bar.x + bar.width / 2.0f - width / 2.0f;
        if (x < bounds.x)
        {
            x = bounds.x;
        }
        if (x + width > bounds.x + bounds.width)
        {
            x = bounds.x + bounds.width - width;
        }
        float y = bar.y - 30.0f;
        if (y < bounds.y)
        {
            y = bounds.y;
        }
        Rectangle box = { x, y, width, 24.0f };
        drawRoundedRect(box, 8.0f, toRaylib(theme.getElevated()));
        Fonts::drawTextCentred(text, box, Theme::FONT_META, toRaylib(theme.getTextMain()));
    }
}
