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

std::vector<std::string> SearchEngine::findTags(const std::string& query) const
{
    return posts.findTags(query);
}
