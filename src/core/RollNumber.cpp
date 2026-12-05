#include "core/RollNumber.h"

#include "core/ErrorState.h"

RollNumber::RollNumber()
    : value("")
{
}

RollNumber::RollNumber(const std::string& text)
    : value("")
{
    if (!isValid(text))
    {
        ErrorState::report(ErrorState::VALIDATION, "Use the campus format, for example i26-1234.");
        return;   // the roll number stays empty
    }
    value = toLowercase(text);
}

bool RollNumber::isValid(const std::string& text)
{
    // Exactly 8 characters: i N N - N N N N
    if (text.size() != 8)
    {
        return false;
    }

    std::string lower = toLowercase(text);
    if (lower[0] != 'i')
    {
        return false;
    }
    if (lower[3] != '-')
    {
        return false;
    }

    // Positions 1-2 and 4-7 must be digits.
    for (int i = 1; i < 8; i++)
    {
        if (i == 3)
        {
            continue;   // the dash, already checked
        }
        if (lower[i] < '0' || lower[i] > '9')
        {
            return false;
        }
    }
    return true;
}

std::string RollNumber::getText() const
{
    return value;
}

bool RollNumber::isEmpty() const
{
    return value.empty();
}

std::string RollNumber::toLowercase(const std::string& text)
{
    std::string result = text;
    for (std::size_t i = 0; i < result.size(); i++)
    {
        if (result[i] >= 'A' && result[i] <= 'Z')
        {
            result[i] = static_cast<char>(result[i] - 'A' + 'a');
        }
    }
    return result;
}

bool operator==(const RollNumber& left, const RollNumber& right)
{
    return left.value == right.value;
}

bool operator!=(const RollNumber& left, const RollNumber& right)
{
    return left.value != right.value;
}
