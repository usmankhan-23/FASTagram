#pragma once

#include "models/Account.h"

// A teacher's account (A3). Faculty may publish notice posts (X2).
class FacultyAccount : public Account
{
public:
    FacultyAccount(const std::string& username, const std::string& displayName,
                   const std::string& password, const std::string& department);
    FacultyAccount();

    std::uint8_t getTypeTag() const override;
    std::string getTypeName() const override;
    bool canPostNotice() const override;
    std::string getDetailLine() const override;

    std::string getDepartment() const;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string department;
};
