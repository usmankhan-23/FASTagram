#pragma once

#include <cstdint>
#include <string>

#include "core/Serializable.h"
#include "core/Time.h"

// PostReport - "account R reported post P for this reason". Kept in
// moderation.dat (and listed in the readable reports.txt queue) until an
// admin reviews the post. Refers to the post and the reporter BY ID.
class PostReport : public Serializable
{
public:
    static const std::uint8_t TAG_REPORT = 1;   // record tag in moderation.dat
    enum Reason { SPAM = 0, HARASSMENT = 1, HATE = 2, PERSONAL_INFO = 3, OTHER = 4 };
    static const int REASON_COUNT = 5;
    static const int MAX_NOTE_LENGTH = 120;

    PostReport(int postId, int reporterId, int reason, const std::string& note, const Time& when);
    PostReport();   // for loading

    int getPostId() const;
    int getReporterId() const;
    Reason getReason() const;
    std::string getNote() const;
    Time getCreatedAt() const;
    bool isValid() const;   // false if the constructor found a broken rule

    static std::string getReasonName(int reason);

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    int postId;
    int reporterId;
    Reason reason;
    std::string note;
    Time createdAt;
    bool valid;
};
