#include "models/StudentAccount.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

StudentAccount::StudentAccount(const std::string& username, const std::string& displayName,
                               const std::string& password, const RollNumber& number)
    : Account(username, displayName, password),
      rollNumber(number)
{
}

StudentAccount::StudentAccount()
    : Account()
{
}

std::uint8_t StudentAccount::getTypeTag() const
{
    return TAG_STUDENT;
}

std::string StudentAccount::getTypeName() const
{
    return "Student";
}

std::string StudentAccount::getRollNumberText() const
{
    return rollNumber.getText();
}

std::string StudentAccount::getDetailLine() const
{
    return "Student - " + rollNumber.getText();
}

void StudentAccount::write(std::ostream& out) const
{
    Account::write(out);   // base part first
    BinaryIO::writeString(out, rollNumber.getText());
}

void StudentAccount::read(std::istream& in)
{
    Account::read(in);
    std::string text = BinaryIO::readString(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (!RollNumber::isValid(text))
    {
        ErrorState::report(ErrorState::FILE, "users.dat: a student has a damaged roll number.");
        return;
    }
    rollNumber = RollNumber(text);
}
