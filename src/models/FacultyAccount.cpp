#include "models/FacultyAccount.h"

#include "core/BinaryIO.h"

FacultyAccount::FacultyAccount(const std::string& username, const std::string& displayName,
                               const std::string& password, const std::string& departmentName)
    : Account(username, displayName, password),
      department(departmentName)
{
}

FacultyAccount::FacultyAccount()
    : Account()
{
}

std::uint8_t FacultyAccount::getTypeTag() const
{
    return TAG_FACULTY;
}

std::string FacultyAccount::getTypeName() const
{
    return "Faculty";
}

bool FacultyAccount::canPostNotice() const
{
    return true;
}

std::string FacultyAccount::getDetailLine() const
{
    if (department.empty())
    {
        return "Faculty";
    }
    return "Faculty - " + department;
}

std::string FacultyAccount::getDepartment() const
{
    return department;
}

void FacultyAccount::write(std::ostream& out) const
{
    Account::write(out);
    BinaryIO::writeString(out, department);
}

void FacultyAccount::read(std::istream& in)
{
    Account::read(in);
    department = BinaryIO::readString(in);
}
