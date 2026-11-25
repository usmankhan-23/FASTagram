#pragma once

#include "core/RollNumber.h"
#include "models/Account.h"

// A student's account (A3). Students sign up with a roll number (X1);
// the RollNumber value class checks its own format.
class StudentAccount : public Account
{
public:
    // Sign-up: CONSTRUCTOR CHAINING - Account(...) runs first and checks
    // the username, display name and password; then the roll number is set.
    StudentAccount(const std::string& username, const std::string& displayName,
                   const std::string& password, const RollNumber& rollNumber);

    // Loading (used by the AccountFactory, then read() fills it).
    StudentAccount();

    std::uint8_t getTypeTag() const override;
    std::string getTypeName() const override;
    std::string getRollNumberText() const override;
    std::string getDetailLine() const override;

    // The derived part (the roll number) is written after the base part.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    RollNumber rollNumber;
};
