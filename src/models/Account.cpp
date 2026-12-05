#include "models/Account.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"
#include "core/PasswordHasher.h"
#include "core/TextParser.h"

// The static member must be defined once in a .cpp file.
int Account::nextId = 1;

Account::Account(const std::string& newUsername, const std::string& newDisplayName,
                 const std::string& password)
    : id(0),
      privateAccount(false),
      createdAt(Time::now())
{
    // The setters check every rule. If one reports an error, the constructor
    // stops here: the account gets no Id and the factory deletes it, so an
    // invalid account cannot exist.
    setUsername(newUsername);
    if (ErrorState::hasError())
    {
        return;
    }
    setDisplayName(newDisplayName);
    if (ErrorState::hasError())
    {
        return;
    }
    setPassword(password);
    if (ErrorState::hasError())
    {
        return;
    }

    // Only a fully valid account takes an Id.
    id = nextId;
    nextId++;
}

Account::Account()
    : id(0),
      privateAccount(false),
      createdAt(Time::now())
{
}

Account::~Account()
{
}

// ---------------------------------------------------------------------------
// Default answers; derived classes override the ones that differ.
// ---------------------------------------------------------------------------

bool Account::canPostNotice() const
{
    return false;
}

bool Account::canDeleteAnyPost() const
{
    return false;
}

std::string Account::getRollNumberText() const
{
    return "";
}

std::string Account::getDetailLine() const
{
    return getTypeName();
}

bool Account::hasSocietyPage() const
{
    return false;
}

bool Account::repliesAutomatically() const
{
    return false;
}

std::string Account::makeReply(const std::string& message) const
{
    (void)message;
    return "";
}

// ---------------------------------------------------------------------------
// Getters
// ---------------------------------------------------------------------------

int Account::getId() const
{
    return id;
}

std::string Account::getUsername() const
{
    return username;
}

std::string Account::getDisplayName() const
{
    return displayName;
}

std::string Account::getBio() const
{
    return bio;
}

bool Account::isPrivate() const
{
    return privateAccount;
}

Time Account::getCreatedAt() const
{
    return createdAt;
}

std::string Account::getAvatarName() const
{
    return avatarName;
}

bool Account::showsContentTo(int viewerId, bool viewerFollows) const
{
    if (viewerId == id)
    {
        return true;          // you always see your own posts
    }
    if (!privateAccount)
    {
        return true;          // public account
    }
    return viewerFollows;     // private: approved followers only
}

// ---------------------------------------------------------------------------
// Rules and validated setters
// ---------------------------------------------------------------------------

std::string Account::cleanUsername(const std::string& text)
{
    std::string name = TextParser::toLowercase(text);
    if (name.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Please enter a username.");
        return "";
    }
    if (static_cast<int>(name.size()) < MIN_USERNAME_LENGTH ||
        static_cast<int>(name.size()) > MAX_USERNAME_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Usernames are 3 to 20 characters long.");
        return "";
    }
    for (std::size_t i = 0; i < name.size(); i++)
    {
        if (!TextParser::isNameCharacter(name[i]))
        {
            ErrorState::report(ErrorState::VALIDATION, "Use only letters, digits, '_' and '.'.");
            return "";
        }
    }
    return name;
}

void Account::checkDisplayName(const std::string& text)
{
    if (text.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Please enter a display name.");
        return;
    }
    if (static_cast<int>(text.size()) > MAX_DISPLAY_NAME_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Display names are at most 30 characters.");
        return;
    }
}

void Account::checkPasswordRule(const std::string& password)
{
    if (password.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Please enter a password.");
        return;
    }
    if (static_cast<int>(password.size()) < MIN_PASSWORD_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Passwords need at least 6 characters.");
        return;
    }
    if (static_cast<int>(password.size()) > MAX_PASSWORD_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Passwords are at most 64 characters.");
        return;
    }
}

void Account::setUsername(const std::string& newUsername)
{
    std::string cleaned = cleanUsername(newUsername);
    if (ErrorState::hasError())
    {
        return;   // a broken rule: the username stays as it was
    }
    username = cleaned;
}

void Account::setDisplayName(const std::string& newDisplayName)
{
    checkDisplayName(newDisplayName);
    if (ErrorState::hasError())
    {
        return;
    }
    displayName = newDisplayName;
}

void Account::setBio(const std::string& newBio)
{
    if (static_cast<int>(newBio.size()) > MAX_BIO_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "The bio is at most 150 characters.");
        return;
    }
    bio = newBio;
}

void Account::setPassword(const std::string& newPassword)
{
    checkPasswordRule(newPassword);
    if (ErrorState::hasError())
    {
        return;
    }
    storeNewPasswordRecord(newPassword);
}

// Only a fresh random salt and the PBKDF2 record are kept - never the
// password itself. Both are made first and stored only if both worked, so a
// failure never leaves the account with half a record.
void Account::storeNewPasswordRecord(const std::string& password)
{
    std::string newSalt = PasswordHasher::makeSalt();
    if (ErrorState::hasError())
    {
        return;
    }
    std::string newRecord = PasswordHasher::makeRecord(newSalt, password);
    if (ErrorState::hasError())
    {
        return;
    }
    passwordSalt = newSalt;
    passwordHash = newRecord;
}

void Account::setPrivate(bool makePrivate)
{
    privateAccount = makePrivate;
}

void Account::setAvatarName(const std::string& imageName)
{
    if (imageName.size() > 200)
    {
        ErrorState::report(ErrorState::VALIDATION, "That picture name is too long.");
        return;
    }
    avatarName = imageName;
}

bool Account::checkPassword(const std::string& password) const
{
    return verifyPassword(password) == PasswordHasher::MATCH;
}

PasswordHasher::Result Account::verifyPassword(const std::string& password) const
{
    return PasswordHasher::check(passwordSalt, password, passwordHash);
}

bool Account::needsPasswordUpgrade() const
{
    return PasswordHasher::needsUpgrade(passwordHash);
}

void Account::upgradePasswordRecord(const std::string& verifiedPassword)
{
    storeNewPasswordRecord(verifiedPassword);
}

// ---------------------------------------------------------------------------
// Serializable
// Layout of the base part: Id, created time, private flag, then the texts
// (each as length + characters, done by BinaryIO::writeString).
// ---------------------------------------------------------------------------

void Account::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt64(out, createdAt.getSeconds());
    BinaryIO::writeBool(out, privateAccount);
    BinaryIO::writeString(out, username);
    BinaryIO::writeString(out, displayName);
    BinaryIO::writeString(out, bio);
    BinaryIO::writeString(out, passwordSalt);
    BinaryIO::writeString(out, passwordHash);
    BinaryIO::writeString(out, avatarName);
}

void Account::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    createdAt = Time(BinaryIO::readInt64(in));
    privateAccount = BinaryIO::readBool(in);
    std::string loadedUsername = BinaryIO::readString(in);
    std::string loadedDisplayName = BinaryIO::readString(in);
    std::string loadedBio = BinaryIO::readString(in);
    passwordSalt = BinaryIO::readString(in);
    passwordHash = BinaryIO::readString(in);
    avatarName = BinaryIO::readString(in);

    // Re-establish the invariants: a damaged file must not create an
    // account that breaks the rules. A rule problem becomes a file problem.
    if (id <= 0 || passwordSalt.empty() || passwordHash.empty())
    {
        ErrorState::report(ErrorState::FILE, "users.dat: an account record is damaged.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // the record could not be read completely
    }
    setUsername(loadedUsername);
    if (!ErrorState::hasError())
    {
        setDisplayName(loadedDisplayName);
    }
    if (!ErrorState::hasError())
    {
        setBio(loadedBio);
    }
    if (ErrorState::hasValidationError())
    {
        // A broken rule in a loaded account is a FILE problem.
        std::string problem = ErrorState::getMessage();
        ErrorState::clear();
        ErrorState::report(ErrorState::FILE, "users.dat: an account breaks the rules (" + problem + ")");
        return;
    }

    // The next new account must get a bigger Id than every loaded one.
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int Account::getNextId()
{
    return nextId;
}

void Account::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
