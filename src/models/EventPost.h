#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "core/Time.h"
#include "models/Post.h"

// X3: an event - a title, a date and time, and a venue (plus optional
// details in the caption), with Going / Maybe / Can't-go answers.
//
// The RSVP RULES live inside the event: each account has ONE answer in the
// post's own list. Answering again CHANGES the answer instead of adding a
// second one, so the counts can never be wrong - the class validates, the
// screens only submit (like the poll, P4).
//
// The answer is given through the same virtual vote() that polls use
// (POLYMORPHISM): the card, the screens and the PostManager pass a "vote"
// on without knowing whether the post is a poll or an event.
class EventPost : public Post
{
public:
    enum Answer { GOING = 0, MAYBE = 1, CANNOT_GO = 2 };
    static const int ANSWER_COUNT = 3;
    static const int MAX_TITLE_LENGTH = 60;
    static const int MAX_VENUE_LENGTH = 60;

    // For a new event. Reports a validation error (ErrorState): empty or too long title
    // or venue, or a time that has already passed.
    EventPost(int authorId, int groupId, const std::string& title, const Time& startsAt,
              const std::string& venue, const std::string& details);
    EventPost();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getKindName() const override;
    void paint(PostPainter& painter) const override;
    std::string getSearchText() const override;
    std::string getShortText() const override;

    std::string getTitle() const;
    std::string getVenue() const;
    Time getStartsAt() const;
    bool hasStarted(const Time& now) const;

    int countAnswers(int answer) const;   // how many chose GOING, MAYBE or CANNOT_GO
    int getAnswerOf(int accountId) const; // -1 = no answer yet

    // RSVP: a new answer is added, a different one replaces the old one.
    // Returns false (nothing changes) for a bad answer or the same answer again.
    bool vote(int accountId, int answer) override;

    // Campus events (EventManager): taking an answer back ("Leave"), the
    // accounts with one answer (the organiser's attendee list), and a new
    // title, venue or time chosen by the organiser. reschedule() checks the
    // same rules as the constructor and changes nothing if one is broken.
    bool clearAnswer(int accountId);
    DynamicArray<int> getAccountsWithAnswer(int answer) const;
    void reschedule(const std::string& newTitle, const std::string& newVenue, const Time& newStartsAt);

    // A deleted account: its comments and likes (base part) and its answer.
    void removeEverythingBy(int accountId) override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static std::string getAnswerName(int answer);   // "Going", "Maybe", "Can't go"

private:
    std::string title;
    std::string venue;
    Time startsAt;
    DynamicArray<int> answerIds;   // entry i: who answered ...
    DynamicArray<int> answers;     // ... and what
};
