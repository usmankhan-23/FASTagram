#include "models/EventPost.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"
#include "core/PostPainter.h"

EventPost::EventPost(int authorId, int groupId, const std::string& eventTitle, const Time& when,
                     const std::string& where, const std::string& details)
    : Post(authorId, groupId, details),   // the caption holds the optional details
      title(eventTitle),
      venue(where),
      startsAt(when)
{
    if (eventTitle.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Give the event a title.");
        return;
    }
    if (where.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Say where the event takes place.");
        return;
    }
    checkTextLength(eventTitle, MAX_TITLE_LENGTH, "The title");
    checkTextLength(where, MAX_VENUE_LENGTH, "The venue");
    if (!(Time::now() < when))
    {
        ErrorState::report(ErrorState::VALIDATION, "The event must be in the future.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a check failed: no Id is used up
    }
    takeNextId();   // all checks passed
}

EventPost::EventPost()
    : Post()
{
}

std::uint8_t EventPost::getTypeTag() const
{
    return TAG_EVENT;
}

std::string EventPost::getKindName() const
{
    return "Event";
}

void EventPost::paint(PostPainter& painter) const
{
    painter.showEvent(title, startsAt.toDateTimeText(), venue, countAnswers(GOING), countAnswers(MAYBE),
                      countAnswers(CANNOT_GO), getAnswerOf(painter.getViewerId()), hasStarted(Time::now()));
}

std::string EventPost::getSearchText() const
{
    return title + " " + venue + " " + getCaption();
}

std::string EventPost::getShortText() const
{
    return "Event: " + title + " (" + startsAt.toDateTimeText() + ")";
}

std::string EventPost::getTitle() const
{
    return title;
}

std::string EventPost::getVenue() const
{
    return venue;
}

Time EventPost::getStartsAt() const
{
    return startsAt;
}

bool EventPost::hasStarted(const Time& now) const
{
    return !(now < startsAt);
}

int EventPost::countAnswers(int answer) const
{
    int count = 0;
    for (std::size_t i = 0; i < answers.size(); i++)
    {
        if (answers[i] == answer)
        {
            count++;
        }
    }
    return count;
}

int EventPost::getAnswerOf(int accountId) const
{
    for (std::size_t i = 0; i < answerIds.size(); i++)
    {
        if (answerIds[i] == accountId)
        {
            return answers[i];
        }
    }
    return -1;
}

bool EventPost::vote(int accountId, int answer)
{
    if (answer < 0 || answer >= ANSWER_COUNT)
    {
        return false;   // no such answer
    }
    for (std::size_t i = 0; i < answerIds.size(); i++)
    {
        if (answerIds[i] == accountId)
        {
            if (answers[i] == answer)
            {
                return false;   // the same answer again: nothing changes
            }
            answers[i] = answer;   // a second click CHANGES the answer
            return true;
        }
    }
    answerIds.push_back(accountId);   // the first answer of this account
    answers.push_back(answer);
    return true;
}

bool EventPost::clearAnswer(int accountId)
{
    for (std::size_t i = 0; i < answerIds.size(); i++)
    {
        if (answerIds[i] == accountId)
        {
            answerIds.erase(answerIds.begin() + i);
            answers.erase(answers.begin() + i);
            return true;
        }
    }
    return false;   // there was no answer to take back
}

DynamicArray<int> EventPost::getAccountsWithAnswer(int answer) const
{
    DynamicArray<int> result;
    for (std::size_t i = 0; i < answerIds.size(); i++)
    {
        if (answers[i] == answer)
        {
            result.push_back(answerIds[i]);
        }
    }
    return result;
}

void EventPost::reschedule(const std::string& newTitle, const std::string& newVenue, const Time& newStartsAt)
{
    if (newTitle.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Give the event a title.");
        return;
    }
    if (newVenue.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Say where the event takes place.");
        return;
    }
    checkTextLength(newTitle, MAX_TITLE_LENGTH, "The title");
    checkTextLength(newVenue, MAX_VENUE_LENGTH, "The venue");
    if (ErrorState::hasError())
    {
        return;
    }
    if (newStartsAt != startsAt && !(Time::now() < newStartsAt))
    {
        ErrorState::report(ErrorState::VALIDATION, "The event must be in the future.");
        return;
    }
    title = newTitle;
    venue = newVenue;
    startsAt = newStartsAt;
}

void EventPost::removeEverythingBy(int accountId)
{
    Post::removeEverythingBy(accountId);   // comments and likes
    for (std::size_t i = 0; i < answerIds.size(); i++)
    {
        if (answerIds[i] == accountId)
        {
            answerIds.erase(answerIds.begin() + i);
            answers.erase(answers.begin() + i);
            return;
        }
    }
}

std::string EventPost::getAnswerName(int answer)
{
    if (answer == GOING)
    {
        return "Going";
    }
    if (answer == MAYBE)
    {
        return "Maybe";
    }
    return "Can't go";
}

void EventPost::write(std::ostream& out) const
{
    Post::write(out);
    BinaryIO::writeString(out, title);
    BinaryIO::writeString(out, venue);
    BinaryIO::writeInt64(out, startsAt.getSeconds());
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(answerIds.size()));
    for (std::size_t i = 0; i < answerIds.size(); i++)
    {
        BinaryIO::writeInt32(out, answerIds[i]);
        BinaryIO::writeInt32(out, answers[i]);
    }
}

void EventPost::read(std::istream& in)
{
    Post::read(in);
    title = BinaryIO::readString(in);
    venue = BinaryIO::readString(in);
    startsAt = Time(BinaryIO::readInt64(in));
    if (title.empty() || static_cast<int>(title.size()) > MAX_TITLE_LENGTH || venue.empty() ||
        static_cast<int>(venue.size()) > MAX_VENUE_LENGTH)
    {
        ErrorState::report(ErrorState::FILE, "posts.dat: an event record is damaged.");
        return;
    }

    std::int32_t count = BinaryIO::readInt32(in);
    if (count < 0 || count > 1000000)
    {
        ErrorState::report(ErrorState::FILE, "posts.dat: an event has a damaged answer count.");
        return;
    }
    answerIds.clear();
    answers.clear();
    for (std::int32_t i = 0; i < count; i++)
    {
        int accountId = BinaryIO::readInt32(in);
        int answer = BinaryIO::readInt32(in);
        if (answer < 0 || answer >= ANSWER_COUNT)
        {
            ErrorState::report(ErrorState::FILE, "posts.dat: an event answer is damaged.");
            return;
        }
        answerIds.push_back(accountId);
        answers.push_back(answer);
    }
}
