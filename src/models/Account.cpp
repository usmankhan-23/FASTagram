#include "models/Account.h"

#include "core/BinaryIO.h"
#include "core/FileException.h"
#include "core/PasswordHasher.h"
#include "core/TextParser.h"
#include "core/ValidationException.h"

// The static member must be defined once in a .cpp file.
int Account::nextId = 1;

Account::Account(const std::string& newUsername, const std::string& newDisplayName,
                 const std::string& password)
    : id(0),
      privateAccount(false),
      createdAt(Time::now())
{
    // The setters check every rule. If one throws, the account is never
    // created, so an invalid account cannot exist.
    setUsername(newUsername);
    setDisplayName(newDisplayName);
    setPassword(password);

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
        throw ValidationException("Please enter a username.");
    }
    if (static_cast<int>(name.size()) < MIN_USERNAME_LENGTH ||
        static_cast<int>(name.size()) > MAX_USERNAME_LENGTH)
    {
        throw ValidationException("Usernames are 3 to 20 characters long.");
    }
    for (std::size_t i = 0; i < name.size(); i++)
    {
        if (!TextParser::isNameCharacter(name[i]))
        {
            throw ValidationException("Use only letters, digits, '_' and '.'.");
        }
    }
    return name;
}

void Account::checkDisplayName(const std::string& text)
{
    if (text.empty())
    {
        throw ValidationException("Please enter a display name.");
    }
    if (static_cast<int>(text.size()) > MAX_DISPLAY_NAME_LENGTH)
    {
        throw ValidationException("Display names are at most 30 characters.");
    }
}

void Account::checkPasswordRule(const std::string& password)
{
    if (password.empty())
    {
        throw ValidationException("Please enter a password.");
    }
    if (static_cast<int>(password.size()) < MIN_PASSWORD_LENGTH)
    {
        throw ValidationException("Passwords need at least 6 characters.");
    }
    if (static_cast<int>(password.size()) > MAX_PASSWORD_LENGTH)
    {
        throw ValidationException("Passwords are at most 64 characters.");
    }
}

void Account::setUsername(const std::string& newUsername)
{
    username = cleanUsername(newUsername);
}

void Account::setDisplayName(const std::string& newDisplayName)
{
    checkDisplayName(newDisplayName);
    displayName = newDisplayName;
}

void Account::setBio(const std::string& newBio)
{
    if (static_cast<int>(newBio.size()) > MAX_BIO_LENGTH)
    {
        throw ValidationException("The bio is at most 150 characters.");
    }
    bio = newBio;
}

void Account::setPassword(const std::string& newPassword)
{
    checkPasswordRule(newPassword);
    // Only the salt and the hash are kept - never the password itself.
    passwordSalt = PasswordHasher::makeSalt();
    passwordHash = PasswordHasher::hash(passwordSalt, newPassword);
}

void Account::setPrivate(bool makePrivate)
{
    privateAccount = makePrivate;
}

void Account::setAvatarName(const std::string& imageName)
{
    if (imageName.size() > 200)
    {
        throw ValidationException("That picture name is too long.");
    }
    avatarName = imageName;
}

bool Account::checkPassword(const std::string& password) const
{
    return PasswordHasher::matches(passwordSalt, password, passwordHash);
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
        throw FileException("users.dat: an account record is damaged.");
    }
    try
    {
        setUsername(loadedUsername);
        setDisplayName(loadedDisplayName);
        setBio(loadedBio);
    }
    catch (const ValidationException& problem)
    {
        throw FileException(std::string("users.dat: an account breaks the rules (") +
                            problem.what() + ")");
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
