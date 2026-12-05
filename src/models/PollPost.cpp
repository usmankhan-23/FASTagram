#include "models/PollPost.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

PollPost::PollPost(int authorId, int groupId, const std::string& question,
                   const DynamicArray<std::string>& pollOptions)
    : Post(authorId, groupId, question)
{
    if (question.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, "Write the poll question.");
        return;
    }
    for (std::size_t i = 0; i < pollOptions.size(); i++)
    {
        // Empty option boxes are simply skipped.
        if (!pollOptions[i].empty())
        {
            checkTextLength(pollOptions[i], MAX_OPTION_LENGTH, "An option");
            options.push_back(pollOptions[i]);
        }
    }
    if (static_cast<int>(options.size()) < MIN_OPTIONS)
    {
        ErrorState::report(ErrorState::VALIDATION, "A poll needs at least 2 options.");
        return;
    }
    if (static_cast<int>(options.size()) > MAX_OPTIONS)
    {
        ErrorState::report(ErrorState::VALIDATION, "A poll has at most 4 options.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a check failed: no Id is used up
    }
    takeNextId();   // all checks passed
}

PollPost::PollPost()
    : Post()
{
}

std::uint8_t PollPost::getTypeTag() const
{
    return TAG_POLL;
}

std::string PollPost::getKindName() const
{
    return "Poll";
}

void PollPost::paint(PostPainter& painter) const
{
    int myVote = getVoteOf(painter.getViewerId());
    for (int i = 0; i < getOptionCount(); i++)
    {
        painter.showPollOption(options[i], countVotes(i), i == myVote);
    }
}

std::string PollPost::getSearchText() const
{
    std::string text = getCaption();
    for (std::size_t i = 0; i < options.size(); i++)
    {
        text += " " + options[i];
    }
    return text;
}

int PollPost::getOptionCount() const
{
    return static_cast<int>(options.size());
}

std::string PollPost::getOptionText(int option) const
{
    if (option < 0 || option >= getOptionCount())
    {
        return "";
    }
    return options[option];
}

int PollPost::countVotes(int option) const
{
    int count = 0;
    for (std::size_t i = 0; i < voterChoices.size(); i++)
    {
        if (voterChoices[i] == option)
        {
            count++;
        }
    }
    return count;
}

int PollPost::countAllVotes() const
{
    return static_cast<int>(voterIds.size());
}

int PollPost::getVoteOf(int accountId) const
{
    for (std::size_t i = 0; i < voterIds.size(); i++)
    {
        if (voterIds[i] == accountId)
        {
            return voterChoices[i];
        }
    }
    return -1;
}

bool PollPost::vote(int accountId, int option)
{
    if (option < 0 || option >= getOptionCount())
    {
        return false;   // no such option
    }
    if (getVoteOf(accountId) != -1)
    {
        return false;   // one vote per user
    }
    voterIds.push_back(accountId);
    voterChoices.push_back(option);
    return true;
}

void PollPost::removeEverythingBy(int accountId)
{
    Post::removeEverythingBy(accountId);   // comments and likes
    for (std::size_t i = 0; i < voterIds.size(); i++)
    {
        if (voterIds[i] == accountId)
        {
            voterIds.erase(voterIds.begin() + i);
            voterChoices.erase(voterChoices.begin() + i);
            return;
        }
    }
}

void PollPost::write(std::ostream& out) const
{
    Post::write(out);
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(options.size()));
    for (std::size_t i = 0; i < options.size(); i++)
    {
        BinaryIO::writeString(out, options[i]);
    }
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(voterIds.size()));
    for (std::size_t i = 0; i < voterIds.size(); i++)
    {
        BinaryIO::writeInt32(out, voterIds[i]);
        BinaryIO::writeInt32(out, voterChoices[i]);
    }
}

void PollPost::read(std::istream& in)
{
    Post::read(in);
    std::int32_t optionCount = BinaryIO::readInt32(in);
    if (optionCount < MIN_OPTIONS || optionCount > MAX_OPTIONS)
    {
        ErrorState::report(ErrorState::FILE, "posts.dat: a poll has a damaged option count.");
        return;
    }
    options.clear();
    for (std::int32_t i = 0; i < optionCount; i++)
    {
        options.push_back(BinaryIO::readString(in));
    }

    std::int32_t voteCount = BinaryIO::readInt32(in);
    if (voteCount < 0 || voteCount > 1000000)
    {
        ErrorState::report(ErrorState::FILE, "posts.dat: a poll has a damaged vote count.");
        return;
    }
    voterIds.clear();
    voterChoices.clear();
    for (std::int32_t i = 0; i < voteCount; i++)
    {
        int voter = BinaryIO::readInt32(in);
        int choice = BinaryIO::readInt32(in);
        if (choice < 0 || choice >= optionCount)
        {
            ErrorState::report(ErrorState::FILE, "posts.dat: a poll vote points to a missing option.");
            return;
        }
        voterIds.push_back(voter);
        voterChoices.push_back(choice);
    }
}
