#pragma once

#include <cstdint>
#include <string>

// PasswordHasher turns a password into a stored "password record" so that
// the password itself is NEVER stored (features A1 and A2).
//
// ALGORITHM: PBKDF2 with HMAC-SHA-256, done by Windows itself (the CNG
// cryptography API in bcrypt.dll: BCryptDeriveKeyPBKDF2). PBKDF2 repeats
// HMAC-SHA-256 many times (ITERATIONS), so every guess an attacker tries
// costs real computing time. No cryptography is written by hand here.
//
// SALT: 16 random bytes per account from BCryptGenRandom (the operating
// system's cryptographic random generator), stored as 32 hex characters.
// Because every account has its own salt, two people with the same password
// still get different records.
//
// STORED RECORD (in Account::passwordHash), one text with four parts:
//     pbkdf2-sha256$1$600000$<64 hex characters>
//     algorithm    $version$iterations$derived key (32 bytes)
// The iteration count is stored IN the record, so it can be raised later
// without breaking older records (they are upgraded at the next log-in).
//
// LEGACY RECORDS: accounts made before this change store a 16-hex-character
// FNV-1a hash. Those can still be CHECKED (so nobody is locked out), and the
// UserManager replaces them with a new PBKDF2 record right after a correct
// log-in. New records are never made with FNV-1a.
//
// All functions are STATIC: there is nothing to remember between calls.
class PasswordHasher
{
public:
    // What check() found.
    enum Result
    {
        MATCH,      // the password is right
        NO_MATCH,   // the password is wrong
        DAMAGED     // the stored record cannot be read (unknown format/version)
    };

    static const int CURRENT_VERSION = 1;
    static const std::uint32_t CURRENT_ITERATIONS = 600000;   // OWASP 2023 advice for PBKDF2-HMAC-SHA256
    static const std::uint32_t MIN_ITERATIONS = 1000;         // a stored record below this is "damaged"
    static const std::uint32_t MAX_ITERATIONS = 10000000;     // ... and above this too (protects against a hang)
    static const int SALT_BYTES = 16;
    static const int KEY_BYTES = 32;

    // A new random salt: 32 hex characters. Reports a file error
    // (ErrorState) and returns "" if Windows cannot give random bytes.
    static std::string makeSalt();

    // The stored record for this salt and password, made with the current
    // version and iteration count. Reports an error (ErrorState) and
    // returns "" if the salt is not hex or Windows refuses the derivation.
    static std::string makeRecord(const std::string& salt, const std::string& password);

    // Checks a password against a stored record (PBKDF2 or legacy FNV-1a).
    static Result check(const std::string& salt, const std::string& password,
                        const std::string& storedRecord);

    // True if the record should be replaced by a new one: a legacy FNV-1a
    // hash, an older version or fewer iterations than CURRENT_ITERATIONS.
    static bool needsUpgrade(const std::string& storedRecord);

    // True for the old 16-hex-character FNV-1a format.
    static bool isLegacyRecord(const std::string& storedRecord);

private:
    // The old FNV-1a hash (1000 rounds), kept ONLY to check legacy records.
    static std::string legacyHash(const std::string& salt, const std::string& password);

    // PBKDF2-HMAC-SHA256 through Windows CNG. False if Windows refuses.
    static bool derive(const std::string& password, const std::string& saltBytes,
                       std::uint32_t iterations, unsigned char* key);

    // Splits a PBKDF2 record into its parts; false if it is not one.
    static bool parseRecord(const std::string& record, int& version,
                            std::uint32_t& iterations, std::string& keyHex);

    static std::string toHex(const unsigned char* bytes, int count);
    static bool fromHex(const std::string& hex, std::string& bytes);   // false if not hex

    // Compares two texts in a time that does not depend on WHERE they
    // differ, so the time a check takes gives nothing away.
    static bool constantTimeEquals(const std::string& first, const std::string& second);

    static const int LEGACY_ROUNDS = 1000;
};
