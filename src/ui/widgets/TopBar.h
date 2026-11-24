#pragma once

#include <string>

#include "ui/widgets/Button.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/Widget.h"

// TopBar is the bar at the top of the main window. It shows:
//   - a back arrow (only when there is a screen to go back to),
//   - the screen title, or the FASTagram logo on the Home tab,
//   - up to two actions on the right: icons (gear, paper plane) or short
//     text buttons ("Mark all", "Clear").
//
// The ScreenManager asks the visible screen every frame which title and
// actions to show, so the bar always matches the screen.
class TopBar : public Widget
{
public:
    static const int MAX_ACTIONS = 2;

    TopBar();

    void setTitle(const std::string& newTitle);
    void setShowBack(bool show);
    void setShowLogo(bool show);

    // Removes all right-hand actions (called before a screen adds its own).
    void clearActions();

    // Slot 0 is the right-most position, slot 1 is just left of it.
    void setIconAction(int slot, Icons::Type icon, const std::string& tooltipText);
    void setTextAction(int slot, const std::string& text);

    bool wasBackClicked() const;

    // The slot of the action clicked this frame, or -1 if none.
    int getClickedAction() const;

    void update() override;
    void draw() const override;

private:
    // Works out where the back button and the action buttons go.
    void layoutButtons();

    std::string title;
    bool showBack;
    bool showLogo;

    Button backButton;
    Button iconActions[MAX_ACTIONS];
    Button textActions[MAX_ACTIONS];
    bool slotUsed[MAX_ACTIONS];
    bool slotIsText[MAX_ACTIONS];
    int clickedAction;
};
