#include "core/BinaryIO.h"

#include "core/ErrorState.h"

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

// Writes raw bytes and checks that the stream accepted them
// (for example, writing fails if the disk is full).
void BinaryIO::writeBytes(std::ostream& out, const char* data, std::size_t count)
{
    if (ErrorState::hasFileError())
    {
        return;   // writing already failed: the caller will not use this file
    }
    out.write(data, static_cast<std::streamsize>(count));
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write to the file.");
    }
}

// Reads exactly "count" bytes. If fewer bytes were available, the file
// ended too early (it is damaged or cut short), so a FILE error is reported.
// Once a file error is waiting, nothing more is read: the bytes are set to
// zero, so every later read gives 0, false or "" and the loading code stops
// without using a damaged size or count.
void BinaryIO::readBytes(std::istream& in, char* data, std::size_t count)
{
    if (ErrorState::hasFileError())
    {
        for (std::size_t i = 0; i < count; i++)
        {
            data[i] = 0;
        }
        return;
    }
    in.read(data, static_cast<std::streamsize>(count));
    if (!in || in.gcount() != static_cast<std::streamsize>(count))
    {
        for (std::size_t i = 0; i < count; i++)
        {
            data[i] = 0;
        }
        ErrorState::report(ErrorState::FILE, "The file ended too early (it may be damaged).");
    }
}

// ---------------------------------------------------------------------------
// Writing
// ---------------------------------------------------------------------------
//
// out.write() works with characters (bytes), so we use reinterpret_cast to
// look at a number's memory as a sequence of bytes. The bytes are stored in
// the computer's own byte order; this project only runs on Windows PCs,
// which all use the same order, so files stay compatible.

void BinaryIO::writeUInt8(std::ostream& out, std::uint8_t value)
{
    writeBytes(out, reinterpret_cast<const char*>(&value), sizeof(value));
}

void BinaryIO::writeInt32(std::ostream& out, std::int32_t value)
{
    writeBytes(out, reinterpret_cast<const char*>(&value), sizeof(value));
}

void BinaryIO::writeInt64(std::ostream& out, std::int64_t value)
{
    writeBytes(out, reinterpret_cast<const char*>(&value), sizeof(value));
}

// A bool is always stored as exactly one byte: 1 for true, 0 for false.
// (The size of "bool" itself is not fixed by the C++ standard.)
void BinaryIO::writeBool(std::ostream& out, bool value)
{
    std::uint8_t byte = 0;
    if (value)
    {
        byte = 1;
    }
    writeUInt8(out, byte);
}

// A string is stored as its length (int32) followed by its characters.
// We never write the std::string object itself: it contains a pointer to
// memory, and a pointer saved to a file means nothing the next time.
void BinaryIO::writeString(std::ostream& out, const std::string& text)
{
    // Check the size BEFORE converting it to int32: a very long string could
    // otherwise turn into a wrong (even negative) number. We use the same
    // limit as readString(), so anything we save can always be loaded again.
    if (text.size() > static_cast<std::size_t>(MAX_STRING_LENGTH))
    {
        ErrorState::report(ErrorState::FILE, "The text is too long to be saved.");
        return;
    }

    std::int32_t length = static_cast<std::int32_t>(text.size());
    writeInt32(out, length);

    if (length > 0)
    {
        writeBytes(out, text.data(), text.size());
    }
}

// ---------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------

std::uint8_t BinaryIO::readUInt8(std::istream& in)
{
    std::uint8_t value = 0;
    readBytes(in, reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

std::int32_t BinaryIO::readInt32(std::istream& in)
{
    std::int32_t value = 0;
    readBytes(in, reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

std::int64_t BinaryIO::readInt64(std::istream& in)
{
    std::int64_t value = 0;
    readBytes(in, reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

// Only 0 and 1 are valid. Any other byte means the file is damaged.
bool BinaryIO::readBool(std::istream& in)
{
    std::uint8_t byte = readUInt8(in);

    if (byte == 1)
    {
        return true;
    }
    if (byte == 0)
    {
        return false;
    }
    ErrorState::report(ErrorState::FILE, "The file contains an invalid true/false value.");
    return false;
}

std::string BinaryIO::readString(std::istream& in)
{
    std::int32_t length = readInt32(in);

    // Check the length BEFORE making room for the characters.
    // A negative or huge length can only come from a damaged file.
    if (length < 0 || length > MAX_STRING_LENGTH)
    {
        ErrorState::report(ErrorState::FILE, "The file contains an invalid text length.");
        return "";
    }

    // Make a string of the right size, then read the characters into it.
    std::string text(static_cast<std::size_t>(length), ' ');
    if (length > 0)
    {
        readBytes(in, &text[0], text.size());
    }
    return text;
}
