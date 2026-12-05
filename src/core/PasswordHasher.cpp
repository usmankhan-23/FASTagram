#include "core/PasswordHasher.h"

// This file talks to Windows directly (the CNG cryptography API), so it
// includes <windows.h>. It must never include raylib.h (the two headers
// define some of the same names). WIN32_LEAN_AND_MEAN leaves out rarely used
// parts of Windows; NOMINMAX stops Windows from defining min/max macros.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>

#include "core/ErrorState.h"

// bcrypt.lib is part of Windows (no extra library to install). This line asks
// the Visual Studio linker to link it, so the project settings stay unchanged.
#pragma comment(lib, "bcrypt.lib")

static const char* RECORD_NAME = "pbkdf2-sha256";

// NTSTATUS values of 0 and above mean success (the BCRYPT_SUCCESS macro).
static bool succeeded(NTSTATUS status)
{
    return status >= 0;
}

// ---------------------------------------------------------------------------
// Hex helpers
// ---------------------------------------------------------------------------

std::string PasswordHasher::toHex(const unsigned char* bytes, int count)
{
    const char* digits = "0123456789abcdef";
    std::string text;
    for (int i = 0; i < count; i++)
    {
        text += digits[bytes[i] / 16];
        text += digits[bytes[i] % 16];
    }
    return text;
}

static int hexValue(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;   // only lowercase hex is ever written
}

bool PasswordHasher::fromHex(const std::string& hex, std::string& bytes)
{
    bytes.clear();
    if (hex.empty() || hex.size() % 2 != 0)
    {
        return false;
    }
    for (std::size_t i = 0; i < hex.size(); i += 2)
    {
        int high = hexValue(hex[i]);
        int low = hexValue(hex[i + 1]);
        if (high < 0 || low < 0)
        {
            return false;
        }
        bytes += static_cast<char>(high * 16 + low);
    }
    return true;
}

bool PasswordHasher::constantTimeEquals(const std::string& first, const std::string& second)
{
    if (first.size() != second.size())
    {
        return false;   // the lengths are fixed by the format, so this reveals nothing
    }
    // Every character is looked at, even after a difference was found:
    // the differences are collected with OR instead of returning early.
    unsigned char difference = 0;
    for (std::size_t i = 0; i < first.size(); i++)
    {
        difference |= static_cast<unsigned char>(first[i] ^ second[i]);
    }
    return difference == 0;
}

// ---------------------------------------------------------------------------
// Salt and derivation (Windows CNG)
// ---------------------------------------------------------------------------

std::string PasswordHasher::makeSalt()
{
    unsigned char salt[SALT_BYTES] = { 0 };
    // BCRYPT_USE_SYSTEM_PREFERRED_RNG: the system's cryptographic random
    // generator, no algorithm handle needed.
    NTSTATUS status = BCryptGenRandom(nullptr, salt, SALT_BYTES, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    if (!succeeded(status))
    {
        ErrorState::report(ErrorState::FILE, "Windows could not create a random salt for the password.");
        return "";
    }
    return toHex(salt, SALT_BYTES);
}

bool PasswordHasher::derive(const std::string& password, const std::string& saltBytes,
                            std::uint32_t iterations, unsigned char* key)
{
    // An HMAC-SHA-256 "algorithm provider" is PBKDF2's building block.
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr,
                                                  BCRYPT_ALG_HANDLE_HMAC_FLAG);
    if (!succeeded(status))
    {
        return false;
    }

    // Windows wants non-const byte pointers; it does not change the inputs.
    // An empty password is given as a valid pointer with length 0.
    unsigned char emptyByte = 0;
    PUCHAR passwordBytes = password.empty()
        ? &emptyByte
        : reinterpret_cast<PUCHAR>(const_cast<char*>(password.data()));
    PUCHAR salt = reinterpret_cast<PUCHAR>(const_cast<char*>(saltBytes.data()));

    status = BCryptDeriveKeyPBKDF2(algorithm, passwordBytes, static_cast<ULONG>(password.size()),
                                   salt, static_cast<ULONG>(saltBytes.size()),
                                   static_cast<ULONGLONG>(iterations), key, KEY_BYTES, 0);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    return succeeded(status);
}

std::string PasswordHasher::makeRecord(const std::string& salt, const std::string& password)
{
    std::string saltBytes;
    if (!fromHex(salt, saltBytes) || static_cast<int>(saltBytes.size()) != SALT_BYTES)
    {
        ErrorState::report(ErrorState::VALIDATION, "The password salt is not valid.");
        return "";
    }
    unsigned char key[KEY_BYTES] = { 0 };
    if (!derive(password, saltBytes, CURRENT_ITERATIONS, key))
    {
        ErrorState::report(ErrorState::FILE, "Windows could not protect the password.");
        return "";
    }
    std::string record = std::string(RECORD_NAME) + "$" + std::to_string(CURRENT_VERSION) + "$" +
                         std::to_string(CURRENT_ITERATIONS) + "$" + toHex(key, KEY_BYTES);
    SecureZeroMemory(key, sizeof(key));   // do not leave the key lying in memory
    return record;
}

// ---------------------------------------------------------------------------
// Records
// ---------------------------------------------------------------------------

bool PasswordHasher::parseRecord(const std::string& record, int& version,
                                 std::uint32_t& iterations, std::string& keyHex)
{
    // Four parts separated by '$'.
    std::string parts[4];
    int partCount = 0;
    for (std::size_t i = 0; i < record.size(); i++)
    {
        if (record[i] == '$')
        {
            partCount++;
            if (partCount >= 4)
            {
                return false;   // too many parts
            }
        }
        else
        {
            parts[partCount] += record[i];
        }
    }
    if (partCount != 3 || parts[0] != RECORD_NAME)
    {
        return false;
    }

    // Version and iterations: digits only, read digit by digit (at most 9
    // digits, so the numbers always fit).
    for (int p = 1; p <= 2; p++)
    {
        if (parts[p].empty() || parts[p].size() > 9)
        {
            return false;
        }
        for (std::size_t i = 0; i < parts[p].size(); i++)
        {
            if (parts[p][i] < '0' || parts[p][i] > '9')
            {
                return false;
            }
        }
    }
    version = 0;
    for (std::size_t i = 0; i < parts[1].size(); i++)
    {
        version = version * 10 + (parts[1][i] - '0');
    }
    iterations = 0;
    for (std::size_t i = 0; i < parts[2].size(); i++)
    {
        iterations = iterations * 10 + static_cast<std::uint32_t>(parts[2][i] - '0');
    }
    keyHex = parts[3];
    return true;
}

bool PasswordHasher::isLegacyRecord(const std::string& storedRecord)
{
    if (storedRecord.size() != 16)
    {
        return false;
    }
    for (std::size_t i = 0; i < storedRecord.size(); i++)
    {
        if (hexValue(storedRecord[i]) < 0)
        {
            return false;
        }
    }
    return true;
}

PasswordHasher::Result PasswordHasher::check(const std::string& salt, const std::string& password,
                                             const std::string& storedRecord)
{
    if (isLegacyRecord(storedRecord))
    {
        // Old account: compare with the old FNV-1a hash (only for checking).
        return constantTimeEquals(legacyHash(salt, password), storedRecord) ? MATCH : NO_MATCH;
    }

    int version = 0;
    std::uint32_t iterations = 0;
    std::string keyHex;
    std::string saltBytes;
    std::string storedKey;
    if (!parseRecord(storedRecord, version, iterations, keyHex) ||
        version != CURRENT_VERSION ||
        iterations < MIN_ITERATIONS || iterations > MAX_ITERATIONS ||
        !fromHex(keyHex, storedKey) || static_cast<int>(storedKey.size()) != KEY_BYTES ||
        !fromHex(salt, saltBytes) || saltBytes.empty())
    {
        return DAMAGED;   // unknown format or version: never guess
    }

    unsigned char key[KEY_BYTES] = { 0 };
    if (!derive(password, saltBytes, iterations, key))
    {
        return DAMAGED;   // Windows refused: the password cannot be checked
    }
    bool same = constantTimeEquals(toHex(key, KEY_BYTES), keyHex);
    SecureZeroMemory(key, sizeof(key));
    return same ? MATCH : NO_MATCH;
}

bool PasswordHasher::needsUpgrade(const std::string& storedRecord)
{
    if (isLegacyRecord(storedRecord))
    {
        return true;
    }
    int version = 0;
    std::uint32_t iterations = 0;
    std::string keyHex;
    if (!parseRecord(storedRecord, version, iterations, keyHex))
    {
        return false;   // damaged: check() refuses it, nothing to upgrade
    }
    return version < CURRENT_VERSION || iterations < CURRENT_ITERATIONS;
}

// ---------------------------------------------------------------------------
// Legacy FNV-1a (checking old records only)
// ---------------------------------------------------------------------------

std::string PasswordHasher::legacyHash(const std::string& salt, const std::string& password)
{
    // FNV-1a: start with a fixed "offset" number; for every character, mix
    // the character in with XOR (^) and multiply by a fixed prime. This is
    // the exact formula older versions of FASTagram stored.
    const std::uint64_t offset = 14695981039346656037ULL;
    const std::uint64_t prime = 1099511628211ULL;

    std::string text = salt + password;
    std::uint64_t value = offset;
    for (int round = 0; round < LEGACY_ROUNDS; round++)
    {
        for (std::size_t i = 0; i < text.size(); i++)
        {
            value = value ^ static_cast<unsigned char>(text[i]);
            value = value * prime;
        }
    }

    // 64-bit number -> 16 hex characters.
    const char* digits = "0123456789abcdef";
    std::string result(16, '0');
    for (int i = 15; i >= 0; i--)
    {
        result[i] = digits[value % 16];
        value = value / 16;
    }
    return result;
}
