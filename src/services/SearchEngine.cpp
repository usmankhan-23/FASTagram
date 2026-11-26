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
    std::vector<int> following = users.getFollowingIds(viewerId);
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

std::vector<int> SearchEngine::suggestPeople(int viewerId, int maxCount) const
{
    // 1. Everyone followed by someone the viewer follows (each Id once).
    std::vector<int> candidates;
    std::vector<int> following = users.getFollowingIds(viewerId);
    for (std::size_t i = 0; i < following.size(); i++)
    {
        std::vector<int> theirs = users.getFollowingIds(following[i]);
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
    std::vector<int> counts;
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

const std::vector<std::string>& SearchEngine::getRecentSearches(int accountId) const
{
    static const std::vector<std::string> none;   // for an account that has not searched yet
    std::map<int, SearchHistory>::const_iterator found = histories.find(accountId);
    if (found == histories.end())
    {
        return none;
    }
    return found->second.getEntries();
}

void SearchEngine::removeRecentSearch(int accountId, int index)
{
    std::map<int, SearchHistory>::iterator found = histories.find(accountId);
    if (found != histories.end())
    {
        found->second.remove(index);
    }
}

void SearchEngine::clearRecentSearches(int accountId)
{
    std::map<int, SearchHistory>::iterator found = histories.find(accountId);
    if (found != histories.end())
    {
        found->second.clear();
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

std::vector<Account*> SearchEngine::findPeople(const std::string& query, int viewerId) const
{
    std::vector<Account*> result;
    if (query.empty())
    {
        return result;
    }
    const std::vector<Account*>& accounts = users.getAccounts();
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

std::vector<Post*> SearchEngine::findPosts(const std::string& query, int viewerId) const
{
    // "#tag" searches the tag index; anything else searches the captions.
    if (!query.empty() && query[0] == '#')
    {
        return posts.getPostsWithTag(query, viewerId);
    }
    return posts.searchPosts(query, viewerId);
}

std::vector<std::string> SearchEngine::findTags(const std::string& query, int viewerId) const
{
    return posts.findTags(query, viewerId);
}
