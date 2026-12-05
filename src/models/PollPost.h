#pragma once

#include "models/Post.h"

// P4: a question (the caption) with two to four options; one vote per user.
//
// The VOTING RULES live inside the poll: vote() refuses a second vote and an
// option that does not exist. So a vote from any screen is a legal vote -
// the class validates, the screens only submit.
class PollPost : public Post
{
public:
    static const int MIN_OPTIONS = 2;
    static const int MAX_OPTIONS = 4;
    static const int MAX_OPTION_LENGTH = 40;

    PollPost(int authorId, int groupId, const std::string& question,
             const DynamicArray<std::string>& options);
    PollPost();

    std::uint8_t getTypeTag() const override;
    std::string getKindName() const override;
    void paint(PostPainter& painter) const override;   // highlights the painter's viewer's vote
    std::string getSearchText() const override;

    int getOptionCount() const;
    std::string getOptionText(int option) const;
    int countVotes(int option) const;
    int countAllVotes() const;
    int getVoteOf(int accountId) const;   // -1 = has not voted

    // Returns false (and changes nothing) for a second vote or a bad option.
    bool vote(int accountId, int option) override;

    // A deleted account: its comments and likes (base part) and its vote.
    void removeEverythingBy(int accountId) override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    DynamicArray<std::string> options;
    DynamicArray<int> voterIds;       // entry i: who voted ...
    DynamicArray<int> voterChoices;   // ... and for which option
};
