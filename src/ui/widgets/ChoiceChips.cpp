#include "ui/widgets/ChoiceChips.h"

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"

ChoiceChips::ChoiceChips()
    : Widget(),
      selected(0),
      changed(false)
{
}

void ChoiceChips::addOption(const std::string& label)
{
    chips.push_back(Button(label, Button::CHIP));
    chips[0].setSelected(selected == 0);
    if (chips.size() - 1 == static_cast<std::size_t>(selected))
    {
        chips.back().setSelected(true);
    }
}

int ChoiceChips::countOptions() const
{
    return static_cast<int>(chips.size());
}

void ChoiceChips::setSelected(int index)
{
    if (index < 0 || index >= static_cast<int>(chips.size()))
    {
        return;
    }
    selected = index;
    for (std::size_t i = 0; i < chips.size(); i++)
    {
        chips[i].setSelected(static_cast<int>(i) == selected);
    }
}

int ChoiceChips::getSelected() const
{
    return selected;
}

std::string ChoiceChips::getSelectedLabel() const
{
    if (selected < 0 || selected >= static_cast<int>(chips.size()))
    {
        return "";
    }
    return chips[static_cast<std::size_t>(selected)].getText();
}

float ChoiceChips::layoutChips(float x, float y, float width)
{
    float chipX = x;
    float chipY = y;
    float height = static_cast<float>(Theme::BUTTON_HEIGHT_SMALL);
    for (std::size_t i = 0; i < chips.size(); i++)
    {
        float chipWidth = Fonts::measureWidth(chips[i].getText(), Theme::FONT_CAPTION + 1) + 28.0f;
        if (chipX > x && chipX + chipWidth > x + width)
        {
            chipX = x;                                  // next line
            chipY += height + Theme::SPACE_S;
        }
        chips[i].setBounds({ chipX, chipY, chipWidth, height });
        chipX += chipWidth + Theme::SPACE_S;
    }
    float used = chips.empty() ? 0.0f : chipY + height - y;
    bounds = { x, y, width, used };
    return used;
}

void ChoiceChips::update()
{
    changed = false;
    if (!visible)
    {
        return;
    }
    for (std::size_t i = 0; i < chips.size(); i++)
    {
        chips[i].update();
        if (chips[i].wasClicked() && static_cast<int>(i) != selected)
        {
            setSelected(static_cast<int>(i));
            changed = true;
        }
    }
}

void ChoiceChips::draw() const
{
    if (!visible)
    {
        return;
    }
    for (std::size_t i = 0; i < chips.size(); i++)
    {
        chips[i].draw();
    }
}

bool ChoiceChips::wasChanged() const
{
    return changed;
}
