#pragma once

#include <cstdint>
#include <istream>
#include <ostream>
#include <string>

#include "core/Serializable.h"

// FileManager owns everything about WHERE data files live and HOW they are
// safely saved. The other managers (UserManager, PostManager, ...) ask it
// for file paths and use it to write/check file headers and records and to
// save safely. No screen ever touches the data files directly.
//
// Its jobs:
//   1. Preparing the data folder.
//   2. Writing and checking the header at the start of every .dat file.
//   3. Writing and reading records (type tag + size + the object's bytes).
//   4. Safe saving: write a temporary file first, then swap it in.
//
// How a manager saves a file:
//   std::ofstream out(fileManager.getTempFilePath("posts.dat"), std::ios::binary);
//   fileManager.writeHeader(out, numberOfPosts);
//   ... write every record ...
//   out.close();
//   fileManager.replaceWithTempFile("posts.dat");
class FileManager
{
public:
    // Version number stored in every .dat header. If the record layout ever
    // changes, this number goes up, and old files can be recognised.
    static const std::int32_t FILE_VERSION = 1;

    // dataFolderPath is the folder that holds all data files, for example
    // "../data/" (the program runs inside the resources folder, and the
    // data folder sits next to it).
    explicit FileManager(const std::string& dataFolderPath);

    // Creates the data folder if it does not exist yet.
    // Throws FileException if the folder cannot be created.
    void prepareDataFolder() const;

    // Full path of a data file, e.g. "posts.dat" -> "../data/posts.dat".
    std::string getFilePath(const std::string& fileName) const;

    // Path of the temporary file used while saving, e.g. "../data/posts.dat.tmp".
    std::string getTempFilePath(const std::string& fileName) const;

    // Writes the header: the magic text "FTG1", FILE_VERSION and the record count.
    void writeHeader(std::ostream& out, std::int32_t recordCount) const;

    // The same, with a version chosen by the caller. Used by a file whose
    // record layout has changed (follows.dat is at version 2).
    void writeHeader(std::ostream& out, std::int32_t recordCount, std::int32_t version) const;

    // Reads and checks the header. Returns the record count.
    // Throws FileException if the magic text, version or count is wrong.
    // Only FILE_VERSION is accepted.
    std::int32_t readHeader(std::istream& in) const;

    // The same, but accepts every version from 1 up to "newestVersion" and
    // tells the caller which one the file has (in "version"), so it can read
    // an older layout and convert it.
    std::int32_t readHeader(std::istream& in, std::int32_t newestVersion, std::int32_t& version) const;

    // True if a file with this name exists in the data folder.
    bool fileExists(const std::string& fileName) const;

    // --- Records (handbook section 5) ---
    // Every record in a .dat file is:
    //   one-byte TYPE TAG | record SIZE in bytes | the object's own data
    // The MANAGER chooses the tag and calls writeRecord; the OBJECT writes
    // the rest itself through Serializable::write(). The size lets the
    // reader check that the object read exactly its own bytes.
    void writeRecord(std::ostream& out, std::uint8_t typeTag, const Serializable& record) const;

    // Reads one record's tag and bytes. The caller lets a FACTORY create
    // the right object for the tag, then calls readRecordInto().
    std::string readRecordBytes(std::istream& in, std::uint8_t& typeTag) const;

    // Lets "record" read itself from the bytes and checks that it used
    // all of them (no more, no less). Throws FileException otherwise.
    void readRecordInto(const std::string& bytes, Serializable& record,
                        const std::string& fileName) const;

    // Puts a fully written temporary file in place of the real file.
    // The old data is kept as a backup until the swap has succeeded
    // (see FileManager.cpp for each step). Throws FileException on failure.
    void replaceWithTempFile(const std::string& fileName) const;

    // Called before loading a file. If a save was interrupted after the old
    // file was moved to the backup but before the new one was in place,
    // the real file is missing and the backup holds the last good data:
    // this function moves the backup back to the real name.
    void restoreBackupIfNeeded(const std::string& fileName) const;

    // Called once at startup, BEFORE any data file is loaded.
    // Looks at every ".bak" file in the data folder and calls
    // restoreBackupIfNeeded() for it, so an interrupted save of ANY file
    // is repaired without keeping a separate list of file names.
    void restoreMissingFilesFromBackups() const;

private:
    // Path of the backup file kept during a save, e.g. "../data/posts.dat.bak".
    std::string getBackupFilePath(const std::string& fileName) const;

    // True if the file or folder exists. Unlike std::filesystem::exists(path),
    // a problem while checking (e.g. no permission) becomes a FileException,
    // so every error from this class is the same, easy-to-catch type.
    bool pathExists(const std::string& path) const;

    std::string dataFolder;
};
