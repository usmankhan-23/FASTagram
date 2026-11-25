#pragma once

#include <string>

// PasswordHasher turns a password into a "hash" so that the password itself
// is NEVER stored (features A1 and A2).
//
// How it works:
//   1. On sign-up a random SALT is made for the account (16 hex characters).
//   2. hash(salt, password) mixes salt + password with the FNV-1a formula,
//      repeated 1000 times, and returns the result as 16 hex characters.
//   3. users.dat stores only the salt and the hash.
//   4. On log-in the typed password is hashed again with the stored salt;
//      if the result equals the stored hash, the password was right.
// Because every account has its own salt, two people with the same
// password still get different hashes.
//
// SECURITY LIMITATIONS - this is for a LOCAL EDUCATIONAL DEMO ONLY:
//   - FNV-1a is NOT a cryptographic hash. It is fast and simple, so a
//     person who copies users.dat could try millions of guesses quickly.
//   - The data files are not encrypted; anyone with the files can read them.
//   - Real applications must use a proper password-hashing library
//     (bcrypt, scrypt or Argon2). That is bonus item B6, which this project
//     did not choose. Do not reuse a real password in FASTagram.
//
// All functions are STATIC: there is nothing to remember between calls.
class PasswordHasher
{
public:
    // A new random salt, 16 hex characters (0-9, a-f).
    static std::string makeSalt();

    // The hash of salt + password, 16 hex characters.
    static std::string hash(const std::string& salt, const std::string& password);

    // True if "password" hashed with "salt" gives "storedHash".
    static bool matches(const std::string& salt, const std::string& password,
                        const std::string& storedHash);

private:
    static const int ROUNDS = 1000;
};
