#include "services/FileManager.h"

#include <filesystem>
#include <sstream>
#include <system_error>
#include <vector>

#include "core/BinaryIO.h"
#include "core/FileException.h"

// The four characters every FASTagram .dat file starts with.
// If a file does not start with them, it is not one of our data files.
static const char MAGIC_TEXT[4] = { 'F', 'T', 'G', '1' };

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
