#include "models/ReactionSet.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

int ReactionSet::findAccount(int accountId) const
{
    for (std::size_t i = 0; i < accountIds.size(); i++)
    {
        if (accountIds[i] == accountId)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

ReactionSet::Change ReactionSet::react(int accountId, Kind kind)
{
    int index = findAccount(accountId);
    if (index == -1)
    {
        accountIds.push_back(accountId);
        kinds.push_back(static_cast<std::uint8_t>(kind));
        return ADDED;
    }
    if (kinds[index] == static_cast<std::uint8_t>(kind))
    {
        // The same reaction again: taken back.
        accountIds.erase(accountIds.begin() + index);
        kinds.erase(kinds.begin() + index);
        return REMOVED;
    }
    kinds[index] = static_cast<std::uint8_t>(kind);
    return CHANGED;
}

void ReactionSet::remove(int accountId)
{
    int index = findAccount(accountId);
    if (index != -1)
    {
        accountIds.erase(accountIds.begin() + index);
        kinds.erase(kinds.begin() + index);
    }
}

void ReactionSet::clear()
{
    accountIds.clear();
    kinds.clear();
}

ReactionSet::Kind ReactionSet::getReactionOf(int accountId) const
{
    int index = findAccount(accountId);
    if (index == -1)
    {
        return NONE;
    }
    return static_cast<Kind>(kinds[index]);
}

int ReactionSet::countOf(Kind kind) const
{
    int count = 0;
    for (std::size_t i = 0; i < kinds.size(); i++)
    {
        if (kinds[i] == static_cast<std::uint8_t>(kind))
        {
            count++;
        }
    }
    return count;
}

int ReactionSet::getTotal() const
{
    return static_cast<int>(accountIds.size());
}

bool ReactionSet::isEmpty() const
{
    return accountIds.empty();
}

int ReactionSet::getAccountId(int index) const
{
    return accountIds[static_cast<std::size_t>(index)];
}

ReactionSet::Kind ReactionSet::getKind(int index) const
{
    return static_cast<Kind>(kinds[static_cast<std::size_t>(index)]);
}

DynamicArray<ReactionSet::Kind> ReactionSet::getKindsByCount() const
{
    DynamicArray<Kind> used;
    for (int k = 1; k <= KIND_COUNT; k++)
    {
        if (countOf(static_cast<Kind>(k)) > 0)
        {
            used.push_back(static_cast<Kind>(k));
        }
    }
    // Insertion sort: bigger count first; equal counts keep their order.
    for (std::size_t i = 1; i < used.size(); i++)
    {
        Kind current = used[i];
        std::size_t j = i;
        while (j > 0 && countOf(used[j - 1]) < countOf(current))
        {
            used[j] = used[j - 1];
            j--;
        }
        used[j] = current;
    }
    return used;
}

void ReactionSet::writeTo(std::ostream& out) const
{
    BinaryIO::writeInt32(out, static_cast<std::int32_t>(accountIds.size()));
    for (std::size_t i = 0; i < accountIds.size(); i++)
    {
        BinaryIO::writeInt32(out, accountIds[i]);
        BinaryIO::writeUInt8(out, kinds[i]);
    }
}

void ReactionSet::readFrom(std::istream& in, const std::string& fileName)
{
    clear();
    std::int32_t count = BinaryIO::readInt32(in);
    if (count < 0 || count > MAX_REACTIONS)
    {
        ErrorState::report(ErrorState::FILE, fileName + ": a reaction list is damaged.");
        return;
    }
    for (std::int32_t i = 0; i < count; i++)
    {
        int accountId = BinaryIO::readInt32(in);
        std::uint8_t kind = BinaryIO::readUInt8(in);
        if (ErrorState::hasError())
        {
            return;
        }
        // The same rules as react(): a valid kind, one reaction per account.
        if (accountId <= 0 || !isValidKind(kind) || findAccount(accountId) != -1)
        {
            ErrorState::report(ErrorState::FILE, fileName + ": a reaction is damaged.");
            return;
        }
        accountIds.push_back(accountId);
        kinds.push_back(kind);
    }
}

bool ReactionSet::isValidKind(int kind)
{
    return kind >= 1 && kind <= KIND_COUNT;
}

std::string ReactionSet::getName(Kind kind)
{
    switch (kind)
    {
    case LOVE:  return "Love";
    case LAUGH: return "Haha";
    case WOW:   return "Wow";
    case SAD:   return "Sad";
    case FIRE:  return "Fire";
    case CLAP:  return "Clap";
    case NONE:  break;
    }
    return "";
}

ReactionSet::Kind ReactionSet::kindFromIndex(int index)
{
    return static_cast<Kind>(index + 1);
}
