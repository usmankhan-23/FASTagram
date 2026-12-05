#pragma once

#include <cstdint>
#include <istream>
#include <ostream>
#include <string>

// BinaryIO is a small helper class for writing and reading basic values
// in binary .dat files. Every model class will use it inside its own
// write() and read() functions, so the file format stays the same everywhere.
//
// Why fixed-size types (std::int32_t, std::int64_t, std::uint8_t)?
// A plain "int" or "long" can have different sizes on different compilers.
// Fixed-size types always use the same number of bytes, so a file written
// today can always be read back the same way.
//
// Rules this class follows (from the handbook):
// - A string is written as its LENGTH first, then its characters.
// - Every read is checked. If the file ends early or holds an impossible
//   value, a file error is reported (ErrorState) instead of returning garbage.
//
// All functions are STATIC: they belong to the class itself, so they are
// called like BinaryIO::writeInt32(out, 5) without creating an object.
class BinaryIO
{
public:
    // Longest string we accept when reading. A damaged file could claim a
    // string is billions of characters long; checking the length BEFORE
    // making space for it stops the program from trying to allocate that.
    static const std::int32_t MAX_STRING_LENGTH = 100000;

    // --- Writing ---
    static void writeUInt8(std::ostream& out, std::uint8_t value);
    static void writeInt32(std::ostream& out, std::int32_t value);
    static void writeInt64(std::ostream& out, std::int64_t value);
    static void writeBool(std::ostream& out, bool value);
    static void writeString(std::ostream& out, const std::string& text);

    // --- Reading (each one reports a file error (ErrorState) on failure) ---
    static std::uint8_t readUInt8(std::istream& in);
    static std::int32_t readInt32(std::istream& in);
    static std::int64_t readInt64(std::istream& in);
    static bool readBool(std::istream& in);
    static std::string readString(std::istream& in);

private:
    // Shared helpers used by the functions above, so the
    // "write bytes" and "read and check bytes" code exists only once.
    static void writeBytes(std::ostream& out, const char* data, std::size_t count);
    static void readBytes(std::istream& in, char* data, std::size_t count);
};
