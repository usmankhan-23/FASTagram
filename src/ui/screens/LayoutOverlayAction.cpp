#include "ui/screens/LayoutOverlayAction.h"

#include "ui/widgets/Widget.h"

std::string LayoutOverlayAction::getName() const
{
    return "Layout overlay";
}

std::string LayoutOverlayAction::getShortcut() const
{
    return "F1";
}

void LayoutOverlayAction::run(ScreenManager& manager)
{
    (void)manager;
    Widget::setLayoutOverlay(!Widget::isLayoutOverlayOn());
}
