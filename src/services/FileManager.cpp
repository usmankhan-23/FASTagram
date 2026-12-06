#include "services/FileManager.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#include "core/DynamicArray.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"
#include "core/Time.h"

// The four characters every FASTagram .dat file starts with.
// If a file does not start with them, it is not one of our data files.
static const char MAGIC_TEXT[4] = { 'F', 'T', 'G', '1' };

// D4: the data files a backup holds. The first nine are REQUIRED (a
// backup without one of them is incomplete); tags.txt can be rebuilt and
// activity.log only grows, so they are copied when they exist. stories.dat
// (S1, R5) is optional too: backups made before stories existed have none.
// The same is true for the files of the later campus features: saved posts,
// events, marketplace, study rooms, lost and found, moderation (and its
// readable reports.txt queue) and analytics.
static const int DATA_FILE_COUNT = 20;
static const int REQUIRED_FILE_COUNT = 9;
static const char* DATA_FILES[DATA_FILE_COUNT] = {
    "users.dat", "follows.dat", "groups.dat", "posts.dat", "comments.dat",
    "messages.dat", "notifications.dat", "config.txt", "users_index.txt",
    "tags.txt", "activity.log", "stories.dat",
    "saved.dat", "events.dat", "market.dat", "rooms.dat", "lostfound.dat",
    "moderation.dat", "analytics.dat", "reports.txt"
};
static const char* RESTORE_MARKER = "restore_pending.txt";

// The newest version of each .dat file this program can read. (The managers
// that write the files hold the same numbers, e.g. follows.dat = version 2.)
static std::int32_t newestVersionOf(const std::string& fileName)
{
    if (fileName == "follows.dat" || fileName == "posts.dat" || fileName == "messages.dat" ||
        fileName == "stories.dat")
    {
        return 2;   // follows.dat: Relation Ids; posts.dat: P9 states;
                    // messages.dat: reactions, unsend and requests (M4, M5);
                    // stories.dat: video stories (B1)
    }
    return FileManager::FILE_VERSION;
}

FileManager::FileManager(const std::string& dataFolderPath)
    : dataFolder(dataFolderPath)
{
}

void FileManager::prepareDataFolder() const
{
    // std::error_code receives the error, so we can report our own clear
    // message (ErrorState) instead.
    std::error_code error;
    std::filesystem::create_directories(dataFolder, error);

    if (error)
    {
        ErrorState::report(ErrorState::FILE, "Could not create the data folder '" + dataFolder +
                           "': " + error.message());
        return;
    }
}

std::string FileManager::getFilePath(const std::string& fileName) const
{
    return dataFolder + fileName;
}

std::string FileManager::getTempFilePath(const std::string& fileName) const
{
    return getFilePath(fileName) + ".tmp";
}

std::string FileManager::getBackupFilePath(const std::string& fileName) const
{
    return getFilePath(fileName) + ".bak";
}

bool FileManager::pathExists(const std::string& path) const
{
    // The error_code version reports problems through "error". A path that
    // simply does not exist is NOT an error (it just returns false); "error"
    // is only set when the check itself failed.
    std::error_code error;
    bool exists = std::filesystem::exists(path, error);
    if (error)
    {
        ErrorState::report(ErrorState::FILE, "Could not check the file '" + path + "': " + error.message());
        return false;
    }
    return exists;
}

bool FileManager::fileExists(const std::string& fileName) const
{
    return pathExists(getFilePath(fileName));
}

// ---------------------------------------------------------------------------
// Records: tag + size + the object's own bytes
// ---------------------------------------------------------------------------

void FileManager::writeRecord(std::ostream& out, std::uint8_t typeTag,
                              const Serializable& record) const
{
    // The object writes itself into memory first (an ostringstream is a
    // "file" that lives in a string), so we know its size before writing.
    std::ostringstream recordBytes(std::ios::binary);
    record.write(recordBytes);
    std::string bytes = recordBytes.str();

    BinaryIO::writeUInt8(out, typeTag);
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(bytes.size()));
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write a record to the data file.");
    }
}

std::string FileManager::readRecordBytes(std::istream& in, std::uint8_t& typeTag) const
{
    typeTag = BinaryIO::readUInt8(in);
    std::int32_t size = BinaryIO::readInt32(in);

    // A damaged size could ask for gigabytes; no real record is that big.
    const std::int32_t MAX_RECORD_SIZE = 10000000;
    if (ErrorState::hasError())
    {
        return "";   // the tag or size could not be read
    }
    if (size < 0 || size > MAX_RECORD_SIZE)
    {
        ErrorState::report(ErrorState::FILE, "A record in the data file has an impossible size.");
        return "";
    }

    std::string bytes(static_cast<std::size_t>(size), '\0');
    if (size > 0)
    {
        in.read(&bytes[0], size);
        if (in.gcount() != size)
        {
            ErrorState::report(ErrorState::FILE, "The data file ends in the middle of a record (it is too short).");
            return "";
        }
    }
    return bytes;
}

void FileManager::readRecordInto(const std::string& bytes, Serializable& record,
                                 const std::string& fileName) const
{
    std::istringstream recordIn(bytes, std::ios::binary);
    record.read(recordIn);
    if (ErrorState::hasError())
    {
        return;   // the object found a problem in its own record
    }

    // After reading, nothing may be left over: peek() returns EOF only if
    // the object used every byte of its record.
    if (recordIn.peek() != std::char_traits<char>::eof())
    {
        ErrorState::report(ErrorState::FILE, fileName + ": a record is longer than its kind expects (damaged file).");
    }
}

// ---------------------------------------------------------------------------
// File header: "FTG1" + version + record count
// ---------------------------------------------------------------------------

void FileManager::writeHeader(std::ostream& out, std::int32_t recordCount) const
{
    writeHeader(out, recordCount, FILE_VERSION);
}

void FileManager::writeHeader(std::ostream& out, std::int32_t recordCount, std::int32_t version) const
{
    // A negative count would make the file unreadable (readHeader rejects it),
    // so refuse it before writing anything.
    if (recordCount < 0)
    {
        ErrorState::report(ErrorState::FILE, "Cannot write a header with a negative record count.");
        return;
    }

    // Write the four magic characters one byte at a time.
    for (int i = 0; i < 4; i++)
    {
        BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(MAGIC_TEXT[i]));
    }

    BinaryIO::writeInt32(out, version);
    BinaryIO::writeInt32(out, recordCount);
}

std::int32_t FileManager::readHeader(std::istream& in) const
{
    // Most files only know one version, so only FILE_VERSION is accepted.
    std::int32_t version = 0;
    return readHeader(in, FILE_VERSION, version);
}

std::int32_t FileManager::readHeader(std::istream& in, std::int32_t newestVersion, std::int32_t& version) const
{
    // 1. Every one of the four magic characters must match.
    for (int i = 0; i < 4; i++)
    {
        std::uint8_t byte = BinaryIO::readUInt8(in);
        if (ErrorState::hasError())
        {
            return 0;   // the file is too short for a header
        }
        if (byte != static_cast<std::uint8_t>(MAGIC_TEXT[i]))
        {
            ErrorState::report(ErrorState::FILE, "This is not a FASTagram data file (wrong header).");
            return 0;
        }
    }

    // 2. The version must be one this program understands (1 to newestVersion).
    version = BinaryIO::readInt32(in);
    if (ErrorState::hasError())
    {
        return 0;
    }
    if (version < 1 || version > newestVersion)
    {
        ErrorState::report(ErrorState::FILE, "The data file has an unsupported version number.");
        return 0;
    }

    // 3. A record count can never be negative.
    std::int32_t recordCount = BinaryIO::readInt32(in);
    if (ErrorState::hasError())
    {
        return 0;
    }
    if (recordCount < 0)
    {
        ErrorState::report(ErrorState::FILE, "The data file has an invalid record count.");
        return 0;
    }

    return recordCount;
}

// ---------------------------------------------------------------------------
// Safe saving
// ---------------------------------------------------------------------------
//
// We do NOT rely on std::filesystem::rename() replacing an existing file,
// because that is not guaranteed to work the same way on every system.
// Instead, every rename below moves a file onto a name that is free.
//
// Starting point: "posts.dat" (old data) and "posts.dat.tmp" (new data,
// already completely written and closed by the caller).
//
//   Step 1. Delete any old "posts.dat.bak" left over from an earlier save.
//   Step 2. Rename "posts.dat"     -> "posts.dat.bak"  (old data kept safe)
//   Step 3. Rename "posts.dat.tmp" -> "posts.dat"      (new data in place)
//   Step 4. Delete "posts.dat.bak" (no longer needed)
//
// Why the old data can never be lost:
// - If anything fails during or before Step 2, "posts.dat" is untouched.
// - If Step 3 fails, we immediately rename the backup back to "posts.dat".
// - If the program crashes between Step 2 and Step 3, "posts.dat" is missing
//   but "posts.dat.bak" still holds the old data; restoreBackupIfNeeded()
//   puts it back the next time the program starts.
// - A leftover ".tmp" file from a crash is harmless: the next save simply
//   overwrites it.
void FileManager::replaceWithTempFile(const std::string& fileName) const
{
    std::string realPath = getFilePath(fileName);
    std::string tempPath = getTempFilePath(fileName);
    std::string backupPath = getBackupFilePath(fileName);
    std::error_code error;

    // The new data must exist before we touch the old file.
    bool tempExists = pathExists(tempPath);
    if (ErrorState::hasError())
    {
        return;
    }
    if (!tempExists)
    {
        ErrorState::report(ErrorState::FILE, "Cannot save '" + fileName + "': the temporary file is missing.");
        return;
    }

    // Step 1: remove an old backup so that Step 2 has a free name to use.
    bool backupExists = pathExists(backupPath);
    if (ErrorState::hasError())
    {
        return;
    }
    if (backupExists)
    {
        std::filesystem::remove(backupPath, error);
        if (error)
        {
            ErrorState::report(ErrorState::FILE, "Cannot save '" + fileName +
                               "': could not remove the old backup: " + error.message());
            return;
        }
    }

    // Step 2: move the current file out of the way (only if it exists;
    // the very first save has no old file).
    bool hadOldFile = pathExists(realPath);
    if (ErrorState::hasError())
    {
        return;
    }
    if (hadOldFile)
    {
        std::filesystem::rename(realPath, backupPath, error);
        if (error)
        {
            // Nothing has changed yet: the old file is still in place.
            ErrorState::report(ErrorState::FILE, "Cannot save '" + fileName +
                               "': could not back up the old file: " + error.message());
            return;
        }
    }

    // Step 3: move the new file into place. The real name is free now.
    std::filesystem::rename(tempPath, realPath, error);
    if (error)
    {
        std::string problem = error.message();

        // Undo Step 2 so the old data is back under its normal name.
        if (hadOldFile)
        {
            std::error_code restoreError;
            std::filesystem::rename(backupPath, realPath, restoreError);
            if (restoreError)
            {
                // The old data is still safe in the .bak file, and
                // restoreMissingFilesFromBackups() will put it back at the next start.
                ErrorState::report(ErrorState::FILE, "Cannot save '" + fileName + "': " + problem +
                                   " (the previous data is kept in the backup file)");
                return;
            }
        }
        ErrorState::report(ErrorState::FILE, "Cannot save '" + fileName + "': " + problem);
        return;
    }

    // Step 4: the save worked, so the backup is no longer needed.
    // If deleting it fails, nothing is lost: Step 1 removes it next time.
    if (hadOldFile)
    {
        std::filesystem::remove(backupPath, error);
    }
}

void FileManager::restoreBackupIfNeeded(const std::string& fileName) const
{
    std::string realPath = getFilePath(fileName);
    std::string backupPath = getBackupFilePath(fileName);

    // Only act when the real file is missing AND a backup exists.
    // If the real file exists, it is the newest good data, so we leave it.
    bool realExists = pathExists(realPath);
    if (ErrorState::hasError())
    {
        return;
    }
    bool backupExists = pathExists(backupPath);
    if (ErrorState::hasError())
    {
        return;
    }
    if (!realExists && backupExists)
    {
        std::error_code error;
        std::filesystem::rename(backupPath, realPath, error);
        if (error)
        {
            ErrorState::report(ErrorState::FILE, "Could not restore the backup of '" + fileName +
                               "': " + error.message());
            return;
        }
    }
}

void FileManager::restoreMissingFilesFromBackups() const
{
    // directory_iterator visits every entry inside the data folder once.
    std::error_code error;
    std::filesystem::directory_iterator folder(dataFolder, error);
    if (error)
    {
        ErrorState::report(ErrorState::FILE, "Could not read the data folder '" + dataFolder +
                           "': " + error.message());
        return;
    }

    // First collect the names, then restore. Renaming files while still
    // walking through the same folder could confuse the iterator.
    DynamicArray<std::string> backedUpFiles;

    // A default-constructed directory_iterator means "the end of the folder".
    // We use a plain while loop (instead of a range-for loop) so that we can
    // pass "error" when moving to the next entry; the range-for version could
    // not report a problem that way.
    std::filesystem::directory_iterator endOfFolder;
    while (folder != endOfFolder)
    {
        const std::filesystem::directory_entry& entry = *folder;

        bool isFile = entry.is_regular_file(error);
        if (error)
        {
            ErrorState::report(ErrorState::FILE, "Could not read the data folder '" + dataFolder +
                               "': " + error.message());
            return;
        }

        // Example: "posts.dat.bak" has the extension ".bak" and the
        // stem "posts.dat" (the name without the last extension).
        std::filesystem::path path = entry.path();
        if (isFile && path.extension() == ".bak")
        {
            // u8string() gives the name as UTF-8 text; unlike string() it
            // cannot fail for unusual characters.
            backedUpFiles.push_back(path.stem().u8string());
        }

        folder.increment(error);
        if (error)
        {
            ErrorState::report(ErrorState::FILE, "Could not read the data folder '" + dataFolder +
                               "': " + error.message());
            return;
        }
    }

    for (const std::string& fileName : backedUpFiles)
    {
        restoreBackupIfNeeded(fileName);
        if (ErrorState::hasError())
        {
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// D4: backup and restore
// ---------------------------------------------------------------------------

std::string FileManager::getBackupsRoot() const
{
    return dataFolder + "backups/";
}

std::string FileManager::getBackupFolderPath(const std::string& backupName) const
{
    return getBackupsRoot() + backupName + "/";
}

// Makes a NEW, empty folder such as "1795600000_backup" and returns its name.
// An existing backup is never reused: create_directory() reports whether it
// really made a new folder, so a name that is already taken (for example a
// second backup in the same second) simply moves on to "_2", "_3", ...
std::string FileManager::makeNewBackupFolder(const std::string& kind) const
{
    std::error_code error;
    std::filesystem::create_directories(getBackupsRoot(), error);   // data/backups itself may exist already
    if (error)
    {
        ErrorState::report(ErrorState::FILE, "Could not create the backups folder: " + error.message());
        return "";
    }

    std::string base = std::to_string(Time::now().getSeconds()) + "_" + kind;
    for (int attempt = 1; attempt <= 1000; attempt++)
    {
        std::string name = base;
        if (attempt > 1)
        {
            name = base + "_" + std::to_string(attempt);
        }
        bool madeNewFolder = std::filesystem::create_directory(getBackupFolderPath(name), error);
        if (error)
        {
            ErrorState::report(ErrorState::FILE, "Could not create the backup folder: " + error.message());
            return "";
        }
        if (madeNewFolder)
        {
            return name;   // a brand-new folder: nothing in it can be overwritten
        }
        // The name is taken: try the next one.
    }
    ErrorState::report(ErrorState::FILE, "Could not find a free name for the backup folder.");
    return "";
}

// Copies every data file that exists into a backup folder.
void FileManager::copyDataFilesInto(const std::string& folderName) const
{
    std::string folder = getBackupFolderPath(folderName);
    for (int i = 0; i < DATA_FILE_COUNT; i++)
    {
        std::string fileName = DATA_FILES[i];
        bool exists = fileExists(fileName);
        if (ErrorState::hasError())
        {
            return;
        }
        if (!exists)
        {
            continue;
        }
        std::error_code error;
        std::filesystem::copy_file(getFilePath(fileName), folder + fileName,
                                   std::filesystem::copy_options::overwrite_existing, error);
        if (error)
        {
            ErrorState::report(ErrorState::FILE, "Could not copy " + fileName + ": " + error.message());
            return;
        }
    }
}

std::string FileManager::createBackup() const
{
    // A backup of incomplete data would be useless, so check first.
    for (int i = 0; i < REQUIRED_FILE_COUNT; i++)
    {
        bool exists = fileExists(DATA_FILES[i]);
        if (ErrorState::hasError())
        {
            return "";
        }
        if (!exists)
        {
            ErrorState::report(ErrorState::FILE, std::string("Cannot make a backup: ") + DATA_FILES[i] + " is missing.");
            return "";
        }
    }

    std::string name = makeNewBackupFolder("backup");
    if (ErrorState::hasError())
    {
        return "";
    }
    copyDataFilesInto(name);
    if (!ErrorState::hasError())
    {
        validateBackup(name);   // the copy itself must be complete and readable
    }
    if (ErrorState::hasError())
    {
        // Never leave a half-made backup behind. The error stays reported.
        std::error_code ignored;
        std::filesystem::remove_all(getBackupFolderPath(name), ignored);
        return "";
    }
    return name;
}

DynamicArray<std::string> FileManager::listBackups() const
{
    DynamicArray<std::string> names;
    bool rootExists = pathExists(getBackupsRoot());
    if (ErrorState::hasError() || !rootExists)
    {
        return names;
    }
    std::error_code error;
    std::filesystem::directory_iterator folder(getBackupsRoot(), error);
    std::filesystem::directory_iterator endOfFolder;
    while (!error && folder != endOfFolder)
    {
        if (folder->is_directory(error))
        {
            names.push_back(folder->path().filename().string());
        }
        folder.increment(error);
    }
    if (error)
    {
        ErrorState::report(ErrorState::FILE, "Could not read the backups folder: " + error.message());
        return names;
    }

    // Newest first. The names start with the time in seconds (always the
    // same number of digits), so a larger name is a newer backup.
    for (std::size_t i = 1; i < names.size(); i++)
    {
        std::size_t j = i;
        while (j > 0 && names[j] > names[j - 1])
        {
            std::string swapName = names[j];
            names[j] = names[j - 1];
            names[j - 1] = swapName;
            j--;
        }
    }
    return names;
}

void FileManager::validateBackup(const std::string& backupName) const
{
    // A name must be one folder inside data/backups, nothing else.
    if (backupName.empty() || backupName.find('/') != std::string::npos ||
        backupName.find('\\') != std::string::npos || backupName.find("..") != std::string::npos)
    {
        ErrorState::report(ErrorState::FILE, "That is not a valid backup name.");
        return;
    }
    std::string folder = getBackupFolderPath(backupName);
    bool folderExists = pathExists(folder);
    if (ErrorState::hasError())
    {
        return;
    }
    if (!folderExists)
    {
        ErrorState::report(ErrorState::FILE, "The backup " + backupName + " does not exist.");
        return;
    }

    // 1. Complete: every required file is there.
    for (int i = 0; i < REQUIRED_FILE_COUNT; i++)
    {
        bool exists = pathExists(folder + DATA_FILES[i]);
        if (ErrorState::hasError())
        {
            return;
        }
        if (!exists)
        {
            ErrorState::report(ErrorState::FILE, std::string("The backup is incomplete: ") + DATA_FILES[i] + " is missing.");
            return;
        }
    }

    // 2. Every .dat file: correct header and complete records, no extra bytes.
    for (int i = 0; i < DATA_FILE_COUNT; i++)
    {
        std::string fileName = DATA_FILES[i];
        if (fileName.size() < 4 || fileName.substr(fileName.size() - 4) != ".dat")
        {
            continue;
        }
        std::ifstream in(folder + fileName, std::ios::binary);
        if (!in)
        {
            ErrorState::report(ErrorState::FILE, "The backup's " + fileName + " cannot be opened.");
            return;
        }
        std::int32_t version = 0;
        std::int32_t count = readHeader(in, newestVersionOf(fileName), version);
        for (std::int32_t r = 0; r < count && !ErrorState::hasError(); r++)
        {
            std::uint8_t tag = 0;
            readRecordBytes(in, tag);
        }
        if (!ErrorState::hasError() && in.peek() != std::char_traits<char>::eof())
        {
            ErrorState::report(ErrorState::FILE, "there are extra bytes after the last record.");
        }
        if (ErrorState::hasError())
        {
            // The same message as before: which file, and what is wrong with it.
            std::string problem = ErrorState::getMessage();
            ErrorState::clear();
            ErrorState::report(ErrorState::FILE, "The backup's " + fileName + " is damaged: " + problem);
            return;
        }
    }
}

void FileManager::scheduleRestore(const std::string& backupName) const
{
    validateBackup(backupName);
    if (ErrorState::hasError())
    {
        return;
    }
    std::ofstream out(getTempFilePath(RESTORE_MARKER));
    out << backupName << "\n";
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not schedule the restore.");
        return;
    }
    replaceWithTempFile(RESTORE_MARKER);
}

std::string FileManager::getScheduledRestore() const
{
    if (!fileExists(RESTORE_MARKER))
    {
        return "";
    }
    std::ifstream in(getFilePath(RESTORE_MARKER));
    std::string name;
    std::getline(in, name);
    return name;
}

void FileManager::cancelScheduledRestore() const
{
    std::error_code error;
    std::filesystem::remove(getFilePath(RESTORE_MARKER), error);
    if (error)
    {
        ErrorState::report(ErrorState::FILE, "Could not cancel the scheduled restore: " + error.message());
    }
}

// Copies each file of a backup folder over the current data file, using the
// safe save (temporary file, then rename), so each file is either the old
// one or the new one - never half of each.
void FileManager::copyBackupIntoData(const std::string& folderPath) const
{
    for (int i = 0; i < DATA_FILE_COUNT; i++)
    {
        std::string fileName = DATA_FILES[i];
        bool exists = pathExists(folderPath + fileName);
        if (ErrorState::hasError())
        {
            return;
        }
        if (!exists)
        {
            // A backup from before stories (or a later optional file)
            // existed restores "none": the current file (already kept in the
            // safety copy) goes.
            if (i >= REQUIRED_FILE_COUNT && fileName.size() > 4 &&
                fileName.substr(fileName.size() - 4) == ".dat")
            {
                std::error_code ignored;
                std::filesystem::remove(getFilePath(fileName), ignored);
            }
            continue;
        }
        std::error_code error;
        std::filesystem::copy_file(folderPath + fileName, getTempFilePath(fileName),
                                   std::filesystem::copy_options::overwrite_existing, error);
        if (error)
        {
            ErrorState::report(ErrorState::FILE, "Could not copy " + fileName + " from the backup: " + error.message());
            return;
        }
        replaceWithTempFile(fileName);
        if (ErrorState::hasError())
        {
            return;
        }
    }
}

std::string FileManager::applyRestore(const std::string& backupName) const
{
    validateBackup(backupName);
    if (ErrorState::hasError())
    {
        return "";
    }

    // 1. Keep the current data safe first.
    std::string safetyName = makeNewBackupFolder("before-restore");
    if (ErrorState::hasError())
    {
        return "";
    }
    copyDataFilesInto(safetyName);
    if (ErrorState::hasError())
    {
        return "";
    }

    // 2. Copy the backup in. If anything fails, put the safety copy back.
    copyBackupIntoData(getBackupFolderPath(backupName));
    if (ErrorState::hasError())
    {
        std::string problem = ErrorState::getMessage();
        ErrorState::clear();
        copyBackupIntoData(getBackupFolderPath(safetyName));
        if (ErrorState::hasError())
        {
            ErrorState::clear();
            ErrorState::report(ErrorState::FILE, std::string("The restore failed (") + problem +
                               ") and the previous data could not be put back automatically. It is kept in data/backups/" +
                               safetyName + ".");
            return "";
        }
        ErrorState::report(ErrorState::FILE, std::string("The restore failed (") + problem +
                           "). Your previous data was put back.");
        return "";
    }
    return safetyName;
}
