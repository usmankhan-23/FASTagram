#pragma once

#include <string>
#include "core/DynamicArray.h"

// BackupController is an ABSTRACT INTERFACE for feature D4 (backup and
// restore). The Application implements it, because only the Application can
// save ALL data first and try loading a backup with fresh managers. The
// screens reach it through the AppServices bundle and never touch a file:
// the copying itself is done by the FileManager (handbook D4).
//
// Every function reports a file error (ErrorState) with a clear message on failure.
class BackupController
{
public:
    virtual ~BackupController() = default;

    // Saves all data, then copies it into a new backup. Returns its name.
    virtual std::string makeBackup() = 0;

    // Backup names, newest first ("<seconds>_backup" or "<seconds>_before-restore").
    virtual DynamicArray<std::string> listBackups() const = 0;

    // Checks the backup completely (files, headers, records, and a trial
    // load) and, only if it is good, schedules it for the next start.
    virtual void scheduleRestore(const std::string& backupName) = 0;

    virtual std::string getScheduledRestore() const = 0;   // "" if none
    virtual void cancelScheduledRestore() = 0;
};
