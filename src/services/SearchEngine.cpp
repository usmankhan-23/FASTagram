#include "services/SearchEngine.h"

#include "core/RollNumber.h"
#include "core/TextParser.h"

SearchEngine::SearchEngine(const UserManager& userManager, const PostManager& postManager,
                           const VisibilityRule& visibilityRule)
    : users(userManager),
      posts(postManager),
      visibility(visibilityRule)
{
}

// ---------------------------------------------------------------------------
// Q4: suggested people
// ---------------------------------------------------------------------------

int SearchEngine::countFollowedByFollowings(int viewerId, int accountId) const
{
    DynamicArray<int> following = users.getFollowingIds(viewerId);
    int count = 0;
    for (std::size_t i = 0; i < following.size(); i++)
    {
        if (users.isFollowing(following[i], accountId))
        {
            count++;
        }
    }
    return count;
}

DynamicArray<int> SearchEngine::suggestPeople(int viewerId, int maxCount) const
{
    // 1. Everyone followed by someone the viewer follows (each Id once).
    DynamicArray<int> candidates;
    DynamicArray<int> following = users.getFollowingIds(viewerId);
    for (std::size_t i = 0; i < following.size(); i++)
    {
        DynamicArray<int> theirs = users.getFollowingIds(following[i]);
        for (std::size_t j = 0; j < theirs.size(); j++)
        {
            int id = theirs[j];
            bool alreadyListed = false;
            for (std::size_t k = 0; k < candidates.size(); k++)
            {
                if (candidates[k] == id)
                {
                    alreadyListed = true;
                }
            }
            // 2. Leave out the viewer, people already followed or asked,
            //    deleted accounts and blocked accounts (the visibility rule).
            if (alreadyListed || id == viewerId || users.isFollowing(viewerId, id) ||
                users.hasRequested(viewerId, id) || users.findAccount(id) == nullptr ||
                !visibility.canSeeAccount(viewerId, id))
            {
                continue;
            }
            candidates.push_back(id);
        }
    }

    // 3. Rank: more of the viewer's followings first; a tie goes to the
    //    smaller Id, so the order is always the same. (Insertion sort: move
    //    each candidate left while it should come before its neighbour.)
    DynamicArray<int> counts;
    for (std::size_t i = 0; i < candidates.size(); i++)
    {
        counts.push_back(countFollowedByFollowings(viewerId, candidates[i]));
    }
    for (std::size_t i = 1; i < candidates.size(); i++)
    {
        std::size_t j = i;
        while (j > 0 && (counts[j] > counts[j - 1] ||
                         (counts[j] == counts[j - 1] && candidates[j] < candidates[j - 1])))
        {
            int id = candidates[j];
            candidates[j] = candidates[j - 1];
            candidates[j - 1] = id;
            int count = counts[j];
            counts[j] = counts[j - 1];
            counts[j - 1] = count;
            j--;
        }
    }

    if (static_cast<int>(candidates.size()) > maxCount)
    {
        candidates.resize(static_cast<std::size_t>(maxCount));
    }
    return candidates;
}

// ---------------------------------------------------------------------------
// Q3: recent searches (the SearchHistory bounds itself)
// ---------------------------------------------------------------------------

void SearchEngine::rememberSearch(int accountId, const std::string& query)
{
    histories[accountId].remember(query);   // [] makes an empty history the first time
}

const DynamicArray<std::string>& SearchEngine::getRecentSearches(int accountId) const
{
    static const DynamicArray<std::string> none;   // for an account that has not searched yet
    int found = histories.indexOf(accountId);
    if (found == -1)
    {
        return none;
    }
    return histories.valueAt(static_cast<std::size_t>(found)).getEntries();
}

void SearchEngine::removeRecentSearch(int accountId, int index)
{
    int found = histories.indexOf(accountId);
    if (found != -1)
    {
        histories.valueAt(static_cast<std::size_t>(found)).remove(index);
    }
}

void SearchEngine::clearRecentSearches(int accountId)
{
    int found = histories.indexOf(accountId);
    if (found != -1)
    {
        histories.valueAt(static_cast<std::size_t>(found)).clear();
    }
}

bool SearchEngine::matchesPerson(const Account& account, const std::string& query) const
{
    std::string text = query;
    if (!text.empty() && text[0] == '@')
    {
        text = text.substr(1);
    }
    if (text.empty())
    {
        return true;
    }

    // A full roll number is compared as a VALUE (RollNumber's operator==).
    if (RollNumber::isValid(text) && !account.getRollNumberText().empty())
    {
        return RollNumber(text) == RollNumber(account.getRollNumberText());
    }
    return TextParser::containsIgnoringCase(account.getDisplayName(), text) ||
           TextParser::containsIgnoringCase(account.getUsername(), text) ||
           TextParser::containsIgnoringCase(account.getRollNumberText(), text);
}

DynamicArray<Account*> SearchEngine::findPeople(const std::string& query, int viewerId) const
{
    DynamicArray<Account*> result;
    if (query.empty())
    {
        return result;
    }
    const DynamicArray<Account*>& accounts = users.getAccounts();
    for (std::size_t i = 0; i < accounts.size(); i++)
    {
        Account* account = accounts[i];
        if (account->getId() != viewerId && visibility.canSeeAccount(viewerId, account->getId()) &&
            matchesPerson(*account, query))
        {
            result.push_back(account);
        }
    }
    return result;
}

DynamicArray<Post*> SearchEngine::findPosts(const std::string& query, int viewerId) const
{
    // "#tag" searches the tag index; anything else searches the captions.
    if (!query.empty() && query[0] == '#')
    {
        return posts.getPostsWithTag(query, viewerId);
    }
    return posts.searchPosts(query, viewerId);
}

DynamicArray<std::string> SearchEngine::findTags(const std::string& query, int viewerId) const
{
    return posts.findTags(query, viewerId);
}
