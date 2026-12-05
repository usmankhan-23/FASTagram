#pragma once

#include <string>

// RollNumber is a VALUE CLASS for a FAST student roll number (feature X1).
//
// Format (the handbook's example "i26-1234"):
//   one campus letter 'i', two digits, a dash, four digits  ->  iNN-NNNN
// Uppercase input such as "I26-1234" is accepted and stored in lowercase,
// so "I26-1234" and "i26-1234" are the same roll number.
//
// The number VALIDATES ITSELF: the constructor checks the text and reports a
// validation error (ErrorState) if it is wrong; callers check it, so a kept RollNumber is
// always valid - the same idea as the Time class (P7). No screen has to
// know the rules; they all live here, in one place.
//
// An EMPTY roll number is allowed too: Faculty, Society, Admin and Bot
// accounts do not have one.
class RollNumber
{
public:
    // An empty roll number (for accounts that are not students).
    RollNumber();

    // Checks and stores the text. Reports a validation error (ErrorState) if it is wrong.
    explicit RollNumber(const std::string& text);

    // True if "text" would make a valid roll number (nothing is reported).
    static bool isValid(const std::string& text);

    std::string getText() const;   // always lowercase, e.g. "i26-1234"
    bool isEmpty() const;

    // Two roll numbers are equal when their (lowercase) texts are equal.
    friend bool operator==(const RollNumber& left, const RollNumber& right);
    friend bool operator!=(const RollNumber& left, const RollNumber& right);

private:
    static std::string toLowercase(const std::string& text);

    std::string value;
};
