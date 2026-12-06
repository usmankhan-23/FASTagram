#include "models/Claim.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int Claim::nextId = 1;

Claim::Claim(int itemPostId, int claimant, const std::string& text)
    : id(0),
      postId(itemPostId),
      claimantId(claimant),
      message(text),
      status(PENDING),
      createdAt(Time::now()),
      resolvedAt(Time(0))
{
    if (static_cast<int>(text.size()) < MIN_MESSAGE_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Describe the item so the owner can check it (at least " +
                                                       std::to_string(MIN_MESSAGE_LENGTH) + " characters).");
        return;
    }
    if (static_cast<int>(text.size()) > MAX_MESSAGE_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "The message can have at most " +
                                                       std::to_string(MAX_MESSAGE_LENGTH) + " characters.");
        return;
    }
    id = nextId;
    nextId++;
}

Claim::Claim()
    : id(0), postId(0), claimantId(0), message(""), status(PENDING), createdAt(Time::now()), resolvedAt(Time(0))
{
}

int Claim::getId() const { return id; }
int Claim::getPostId() const { return postId; }
int Claim::getClaimantId() const { return claimantId; }
std::string Claim::getMessage() const { return message; }
Claim::Status Claim::getStatus() const { return status; }
Time Claim::getCreatedAt() const { return createdAt; }
Time Claim::getResolvedAt() const { return resolvedAt; }
bool Claim::isValid() const { return id > 0; }

void Claim::finish(Status finalStatus, const std::string& what)
{
    if (status != PENDING)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only a pending claim can be " + what + ".");
        return;
    }
    status = finalStatus;
    resolvedAt = Time::now();
}

void Claim::accept() { finish(ACCEPTED, "accepted"); }
void Claim::reject() { finish(REJECTED, "rejected"); }
void Claim::withdraw() { finish(WITHDRAWN, "withdrawn"); }

std::string Claim::getStatusName(int value)
{
    switch (value)
    {
    case PENDING:  return "Waiting";
    case ACCEPTED: return "Accepted";
    case REJECTED: return "Not accepted";
    default:       return "Withdrawn";
    }
}

void Claim::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, id);
    BinaryIO::writeInt32(out, postId);
    BinaryIO::writeInt32(out, claimantId);
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(status));
    BinaryIO::writeInt64(out, createdAt.getSeconds());
    BinaryIO::writeInt64(out, resolvedAt.getSeconds());
    BinaryIO::writeString(out, message);
}

void Claim::read(std::istream& in)
{
    id = BinaryIO::readInt32(in);
    postId = BinaryIO::readInt32(in);
    claimantId = BinaryIO::readInt32(in);
    std::uint8_t statusNumber = BinaryIO::readUInt8(in);
    createdAt = Time(BinaryIO::readInt64(in));
    resolvedAt = Time(BinaryIO::readInt64(in));
    message = BinaryIO::readString(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (id <= 0 || postId <= 0 || claimantId <= 0 || statusNumber > WITHDRAWN ||
        static_cast<int>(message.size()) > MAX_MESSAGE_LENGTH)
    {
        ErrorState::report(ErrorState::FILE, "lostfound.dat: a claim record is damaged.");
        return;
    }
    status = static_cast<Status>(statusNumber);
    if (id >= nextId)
    {
        nextId = id + 1;
    }
}

int Claim::getNextId() { return nextId; }

void Claim::setNextId(int newNextId)
{
    if (newNextId > nextId)
    {
        nextId = newNextId;
    }
}
