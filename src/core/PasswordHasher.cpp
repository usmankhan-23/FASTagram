#include "core/PasswordHasher.h"

#include <cstdint>
#include <random>

// Turns a 64-bit number into 16 hex characters, e.g. 255 -> "00000000000000ff".
static std::string toHex(std::uint64_t number)
{
    const char* digits = "0123456789abcdef";
    std::string text(16, '0');
    for (int i = 15; i >= 0; i--)
    {
        text[i] = digits[number % 16];
        number = number / 16;
    }
    return text;
}

std::string PasswordHasher::makeSalt()
{
    // std::random_device asks the operating system for a random number;
    // it is used once to start (seed) the mt19937 random generator.
    std::random_device randomSource;
    std::mt19937_64 generator(randomSource());
    std::uint64_t randomNumber = generator();
    return toHex(randomNumber);
}

std::string PasswordHasher::hash(const std::string& salt, const std::string& password)
{
    // FNV-1a: start with a fixed "offset" number; for every character,
    // mix the character in with XOR (^) and multiply by a fixed prime.
    const std::uint64_t offset = 14695981039346656037ULL;
    const std::uint64_t prime = 1099511628211ULL;

    std::string text = salt + password;
    std::uint64_t value = offset;

    // Repeating the mixing makes each guess a little slower to check.
    // (Still far too fast to be secure - see the limitations in the header.)
    for (int round = 0; round < ROUNDS; round++)
    {
        for (std::size_t i = 0; i < text.size(); i++)
        {
            value = value ^ static_cast<unsigned char>(text[i]);
            value = value * prime;
        }
    }
    return toHex(value);
}

bool PasswordHasher::matches(const std::string& salt, const std::string& password,
                             const std::string& storedHash)
{
    return hash(salt, password) == storedHash;
}
