#include "services/FileManager.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#include <vector>

#include "core/BinaryIO.h"
#include "core/FileException.h"
#include "core/Time.h"

// The four characters every FASTagram .dat file starts with.
// If a file does not start with them, it is not one of our data files.
static const char MAGIC_TEXT[4] = { 'F', 'T', 'G', '1' };

// D4: the data files a backup holds. The first nine are REQUIRED (a
// backup without one of them is incomplete); tags.txt can be rebuilt and
// activity.log only grows, so they are copied when they exist.
static const int DATA_FILE_COUNT = 11;
static const int REQUIRED_FILE_COUNT = 9;
static const char* DATA_FILES[DATA_FILE_COUNT] = {
    "users.dat", "follows.dat", "groups.dat", "posts.dat", "comments.dat",
    "messages.dat", "notifications.dat", "config.txt", "users_index.txt",
    "tags.txt", "activity.log"
};
static const char* RESTORE_MARKER = "restore_pending.txt";

// The newest version of each .dat file this program can read. (The managers
// that write the files hold the same numbers, e.g. follows.dat = version 2.)
static std::int32_t newestVersionOf(const std::string& fileName)
{
    if (fileName == "follows.dat" || fileName == "posts.dat")
    {
        return 2;   // follows.dat: Relation Ids; posts.dat: P9 states
    }
    return FileManager::FILE_VERSION;
}

FileManager::FileManager(const std::string& dataFolderPath)
    : dataFolder(dataFolderPath)
{
}

void FileManager::prepareDataFolder() const
{
    // std::error_code receives the error instead of the function throwing
    // its own exception, so we can throw our own clear FileException.
    std::error_code error;
    std::filesystem::create_directories(dataFolder, error);

    if (error)
    {
        throw FileException("Could not create the data folder '" + dataFolder +
                            "': " + error.message());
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
    // The error_code version does not throw. A path that simply does not
    // exist is NOT an error (it just returns false); "error" is only set
    // when the check itself failed.
    std::error_code error;
    bool exists = std::filesystem::exists(path, error);
    if (error)
    {
        throw FileException("Could not check the file '" + path + "': " + error.message());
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
        throw FileException("Could not write a record to the data file.");
    }
}

std::string FileManager::readRecordBytes(std::istream& in, std::uint8_t& typeTag) const
{
    typeTag = BinaryIO::readUInt8(in);
    std::int32_t size = BinaryIO::readInt32(in);

    // A damaged size could ask for gigabytes; no real record is that big.
    const std::int32_t MAX_RECORD_SIZE = 10000000;
    if (size < 0 || size > MAX_RECORD_SIZE)
    {
        throw FileException("A record in the data file has an impossible size.");
    }

    std::string bytes(static_cast<std::size_t>(size), '\0');
    if (size > 0)
    {
        in.read(&bytes[0], size);
        if (in.gcount() != size)
        {
            throw FileException("The data file ends in the middle of a record (it is too short).");
        }
    }
    return bytes;
}

void FileManager::readRecordInto(const std::string& bytes, Serializable& record,
                                 const std::string& fileName) const
{
    std::istringstream recordIn(bytes, std::ios::binary);
    record.read(recordIn);

    // After reading, nothing may be left over: peek() returns EOF only if
    // the object used every byte of its record.
    if (recordIn.peek() != std::char_traits<char>::eof())
    {
        throw FileException(fileName + ": a record is longer than its kind expects (damaged file).");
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
        throw FileException("Cannot write a header with a negative record count.");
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
        if (byte != static_cast<std::uint8_t>(MAGIC_TEXT[i]))
        {
            throw FileException("This is not a FASTagram data file (wrong header).");
        }
    }

    // 2. The version must be one this program understands (1 to newestVersion).
    version = BinaryIO::readInt32(in);
    if (version < 1 || version > newestVersion)
    {
        throw FileException("The data file has an unsupported version number.");
    }

    // 3. A record count can never be negative.
    std::int32_t recordCount = BinaryIO::readInt32(in);
    if (recordCount < 0)
    {
        throw FileException("The data file has an invalid record count.");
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
    if (!pathExists(tempPath))
    {
        throw FileException("Cannot save '" + fileName + "': the temporary file is missing.");
    }

    // Step 1: remove an old backup so that Step 2 has a free name to use.
    if (pathExists(backupPath))
    {
        std::filesystem::remove(backupPath, error);
        if (error)
        {
            throw FileException("Cannot save '" + fileName +
                                "': could not remove the old backup: " + error.message());
        }
    }

    // Step 2: move the current file out of the way (only if it exists;
    // the very first save has no old file).
    bool hadOldFile = pathExists(realPath);
    if (hadOldFile)
    {
        std::filesystem::rename(realPath, backupPath, error);
        if (error)
        {
            // Nothing has changed yet: the old file is still in place.
            throw FileException("Cannot save '" + fileName +
                                "': could not back up the old file: " + error.message());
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
                throw FileException("Cannot save '" + fileName + "': " + problem +
                                    " (the previous data is kept in the backup file)");
            }
        }
        throw FileException("Cannot save '" + fileName + "': " + problem);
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
    if (!pathExists(realPath) && pathExists(backupPath))
    {
        std::error_code error;
        std::filesystem::rename(backupPath, realPath, error);
        if (error)
        {
            throw FileException("Could not restore the backup of '" + fileName +
                                "': " + error.message());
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
        throw FileException("Could not read the data folder '" + dataFolder +
                            "': " + error.message());
    }

    // First collect the names, then restore. Renaming files while still
    // walking through the same folder could confuse the iterator.
    std::vector<std::string> backedUpFiles;

    // A default-constructed directory_iterator means "the end of the folder".
    // We use a plain while loop (instead of a range-for loop) so that we can
    // pass "error" when moving to the next entry; the range-for version would
    // throw a std::filesystem error instead of giving us a FileException.
    std::filesystem::directory_iterator endOfFolder;
    while (folder != endOfFolder)
    {
        const std::filesystem::directory_entry& entry = *folder;

        bool isFile = entry.is_regular_file(error);
        if (error)
        {
            throw FileException("Could not read the data folder '" + dataFolder +
                                "': " + error.message());
        }

        // Example: "posts.dat.bak" has the extension ".bak" and the
        // stem "posts.dat" (the name without the last extension).
        std::filesystem::path path = entry.path();
        if (isFile && path.extension() == ".bak")
        {
            // Converting a file name to std::string can fail for unusual
            // characters. Like every other file problem, this is reported
            // as a FileException so the startup code can show it.
            try
            {
                backedUpFiles.push_back(path.stem().string());
            }
            catch (const std::system_error& problem)
            {
                throw FileException("Could not read a backup file name in the data folder '" +
                                    dataFolder + "': " + problem.what());
            }
        }

        folder.increment(error);
        if (error)
        {
            throw FileException("Could not read the data folder '" + dataFolder +
                                "': " + error.message());
        }
    }

    for (const std::string& fileName : backedUpFiles)
    {
        restoreBackupIfNeeded(fileName);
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
        throw FileException("Could not create the backups folder: " + error.message());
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
            throw FileException("Could not create the backup folder: " + error.message());
        }
        if (madeNewFolder)
        {
            return name;   // a brand-new folder: nothing in it can be overwritten
        }
        // The name is taken: try the next one.
    }
    throw FileException("Could not find a free name for the backup folder.");
}

// Copies every data file that exists into a backup folder.
void FileManager::copyDataFilesInto(const std::string& folderName) const
{
    std::string folder = getBackupFolderPath(folderName);
    for (int i = 0; i < DATA_FILE_COUNT; i++)
    {
        std::string fileName = DATA_FILES[i];
        if (!fileExists(fileName))
        {
            continue;
        }
        std::error_code error;
        std::filesystem::copy_file(getFilePath(fileName), folder + fileName,
                                   std::filesystem::copy_options::overwrite_existing, error);
        if (error)
        {
            throw FileException("Could not copy " + fileName + ": " + error.message());
        }
    }
}

std::string FileManager::createBackup() const
{
    // A backup of incomplete data would be useless, so check first.
    for (int i = 0; i < REQUIRED_FILE_COUNT; i++)
    {
        if (!fileExists(DATA_FILES[i]))
        {
            throw FileException(std::string("Cannot make a backup: ") + DATA_FILES[i] + " is missing.");
        }
    }

    std::string name = makeNewBackupFolder("backup");
    try
    {
        copyDataFilesInto(name);
        validateBackup(name);   // the copy itself must be complete and readable
    }
    catch (const FileException&)
    {
        // Never leave a half-made backup behind.
        std::error_code ignored;
        std::filesystem::remove_all(getBackupFolderPath(name), ignored);
        throw;
    }
    return name;
}

std::vector<std::string> FileManager::listBackups() const
{
    std::vector<std::string> names;
    if (!pathExists(getBackupsRoot()))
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
        throw FileException("Could not read the backups folder: " + error.message());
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
        throw FileException("That is not a valid backup name.");
    }
    std::string folder = getBackupFolderPath(backupName);
    if (!pathExists(folder))
    {
        throw FileException("The backup " + backupName + " does not exist.");
    }

    // 1. Complete: every required file is there.
    for (int i = 0; i < REQUIRED_FILE_COUNT; i++)
    {
        if (!pathExists(folder + DATA_FILES[i]))
        {
            throw FileException(std::string("The backup is incomplete: ") + DATA_FILES[i] + " is missing.");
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
            throw FileException("The backup's " + fileName + " cannot be opened.");
        }
        try
        {
            std::int32_t version = 0;
            std::int32_t count = readHeader(in, newestVersionOf(fileName), version);
            for (std::int32_t r = 0; r < count; r++)
            {
                std::uint8_t tag = 0;
                readRecordBytes(in, tag);
            }
            if (in.peek() != std::char_traits<char>::eof())
            {
                throw FileException("there are extra bytes after the last record.");
            }
        }
        catch (const FileException& problem)
        {
            throw FileException("The backup's " + fileName + " is damaged: " + problem.what());
        }
    }
}

void FileManager::scheduleRestore(const std::string& backupName) const
{
    validateBackup(backupName);
    std::ofstream out(getTempFilePath(RESTORE_MARKER));
    out << backupName << "\n";
    out.close();
    if (!out)
    {
        throw FileException("Could not schedule the restore.");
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
        throw FileException("Could not cancel the scheduled restore: " + error.message());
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
        if (!pathExists(folderPath + fileName))
        {
            continue;
        }
        std::error_code error;
        std::filesystem::copy_file(folderPath + fileName, getTempFilePath(fileName),
                                   std::filesystem::copy_options::overwrite_existing, error);
        if (error)
        {
            throw FileException("Could not copy " + fileName + " from the backup: " + error.message());
        }
        replaceWithTempFile(fileName);
    }
}

std::string FileManager::applyRestore(const std::string& backupName) const
{
    validateBackup(backupName);

    // 1. Keep the current data safe first.
    std::string safetyName = makeNewBackupFolder("before-restore");
    copyDataFilesInto(safetyName);

    // 2. Copy the backup in. If anything fails, put the safety copy back.
    try
    {
        copyBackupIntoData(getBackupFolderPath(backupName));
    }
    catch (const FileException& problem)
    {
        try
        {
            copyBackupIntoData(getBackupFolderPath(safetyName));
        }
        catch (const FileException&)
        {
            throw FileException(std::string("The restore failed (") + problem.what() +
                                ") and the previous data could not be put back automatically. It is kept in data/backups/" +
                                safetyName + ".");
        }
        throw FileException(std::string("The restore failed (") + problem.what() +
                            "). Your previous data was put back.");
    }
    return safetyName;
}
