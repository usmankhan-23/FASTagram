#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Toggle.h"

// SettingsScreen (screen 11) - opened from the gear on the Profile tab.
//   Appearance: light/dark theme switch (feature T1).
//   Window:     full screen (F11) and the layout overlay (F1) (T2, T3). The
//               switches run the SAME action objects as the keys (T3).
//   Account:    private account (A5), switch account (A7), export summary
//               (D5), log out (A2) and delete account (A6, after an
//               "Are you sure?" dialog).
class SettingsScreen : public Screen
{
public:
    explicit SettingsScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int LOG_OUT_REQUEST = 1;
    static const int DELETE_REQUEST = 2;
    static const int USAGE_CHOICE_COUNT = 4;   // T5: Off, 15, 30, 60 minutes

    // After logging out or deleting: show another open account, or the Login screen.
    void leaveCurrentAccount();

    void drawToggleRow(Rectangle row, const std::string& label, const std::string& hint,
                       const Toggle& toggle) const;
    void drawLinkRow(const Button& row, const std::string& label, bool danger) const;
    // One card behind a section's rows, with hairlines between them.
    void drawGroup(Rectangle firstRow, int rowCount) const;

    ScrollView scroll;
    Toggle darkThemeToggle;
    Toggle fullScreenToggle;
    Toggle overlayToggle;
    Toggle privateToggle;
    Button switchAccountRow;
    Button exportRow;
    Button logOutRow;
    Button deleteRow;
    Button backupRow;          // D4
    Button restoreRow;         // D4
    Button usageChips[USAGE_CHOICE_COUNT];     // T5: usage reminder choices

    // Positions worked out in update()
    float contentX;
    float contentWidth;
    float appearanceTitleY;
    float windowTitleY;
    float usageTitleY;
    float accountTitleY;
    float dataTitleY;
    float aboutTitleY;
    Rectangle darkRow;
    Rectangle fullScreenRow;
    Rectangle overlayRow;
    Rectangle privateRow;
    Rectangle usageRow;
    float windowInfoY;
};
