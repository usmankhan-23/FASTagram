#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

// RestoreBackupScreen - feature D4 (backup and restore). Opened from Settings.
//
// It lists the backups (newest first). Choosing one asks "Are you sure?";
// the backup is then checked completely and SCHEDULED - it replaces the data
// the next time FASTagram starts, before anything is loaded. A scheduled
// restore can be cancelled here.
//
// The screen never touches a file: it asks the BackupController (the
// Application), which uses the FileManager.
class RestoreBackupScreen : public Screen
{
public:
    explicit RestoreBackupScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onShow() override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

    // "1795600000_backup" -> "25 Nov 2026 14:05" (+ " - safety copy" for a
    // copy made automatically before a restore).
    static std::string describeBackup(const std::string& backupName);

private:
    static const int RESTORE_REQUEST = 1;

    void reload();

    ScrollView scroll;         // many backups: the list scrolls
    DynamicArray<std::string> backups;
    DynamicArray<Button> rows;
    Button cancelScheduledButton;
    std::string scheduled;     // the backup scheduled for the next start, or ""
    int chosenIndex;           // the row waiting for the "Are you sure?" answer
    float listTitleY;
    float noticeY;
};
