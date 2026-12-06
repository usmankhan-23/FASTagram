#include "models/PostReport.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

PostReport::PostReport(int reportedPostId, int reporter, int reasonNumber, const std::string& reportNote,
                       const Time& when)
    : postId(reportedPostId),
      reporterId(reporter),
      reason(OTHER),
      note(reportNote),
      createdAt(when),
      valid(false)
{
    if (reasonNumber < 0 || reasonNumber >= REASON_COUNT)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose why you are reporting this post.");
        return;
    }
    if (static_cast<int>(reportNote.size()) > MAX_NOTE_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Keep the note under " + std::to_string(MAX_NOTE_LENGTH) +
                                                   " characters.");
        return;
    }
    reason = static_cast<Reason>(reasonNumber);
    valid = true;
}

PostReport::PostReport()
    : postId(0),
      reporterId(0),
      reason(OTHER),
      note(""),
      createdAt(),
      valid(true)
{
}

int PostReport::getPostId() const { return postId; }
int PostReport::getReporterId() const { return reporterId; }
PostReport::Reason PostReport::getReason() const { return reason; }
std::string PostReport::getNote() const { return note; }
Time PostReport::getCreatedAt() const { return createdAt; }
bool PostReport::isValid() const { return valid; }

std::string PostReport::getReasonName(int reasonNumber)
{
    switch (reasonNumber)
    {
    case SPAM:          return "Spam";
    case HARASSMENT:    return "Harassment or bullying";
    case HATE:          return "Hate speech";
    case PERSONAL_INFO: return "Shares private information";
    case OTHER:         return "Something else";
    }
    return "Something else";
}

// Layout: post Id, reporter Id, reason byte, note, time.
void PostReport::write(std::ostream& out) const
{
    BinaryIO::writeInt32(out, postId);
    BinaryIO::writeInt32(out, reporterId);
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(reason));
    BinaryIO::writeString(out, note);
    BinaryIO::writeInt64(out, createdAt.getSeconds());
}

void PostReport::read(std::istream& in)
{
    postId = BinaryIO::readInt32(in);
    reporterId = BinaryIO::readInt32(in);
    std::uint8_t reasonByte = BinaryIO::readUInt8(in);
    note = BinaryIO::readString(in);
    createdAt = Time(BinaryIO::readInt64(in));
    if (postId <= 0 || reporterId <= 0 || reasonByte >= REASON_COUNT ||
        static_cast<int>(note.size()) > MAX_NOTE_LENGTH)
    {
        ErrorState::report(ErrorState::FILE, "moderation.dat: a report is damaged.");
        return;
    }
    reason = static_cast<Reason>(reasonByte);
}
