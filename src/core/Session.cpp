#include "core/Session.h"

Session::Session()
    : currentAccountId(NO_ACCOUNT)
{
}

void Session::logIn(int accountId)
{
    if (!isOpen(accountId))
    {
        openAccountIds.push_back(accountId);
    }
    currentAccountId = accountId;
}

void Session::logOut()
{
    forget(currentAccountId);
}

bool Session::switchTo(int accountId)
{
    if (!isOpen(accountId))
    {
        return false;
    }
    currentAccountId = accountId;
    return true;
}

void Session::forget(int accountId)
{
    // Remove the account from the open list.
    for (std::size_t i = 0; i < openAccountIds.size(); i++)
    {
        if (openAccountIds[i] == accountId)
        {
            openAccountIds.erase(openAccountIds.begin() + i);
            break;
        }
    }

    // If it was the current account, another open account takes its place.
    if (currentAccountId == accountId)
    {
        if (openAccountIds.empty())
        {
            currentAccountId = NO_ACCOUNT;
        }
        else
        {
            currentAccountId = openAccountIds[0];
        }
    }
}

bool Session::isSignedIn() const
{
    return currentAccountId != NO_ACCOUNT;
}

int Session::getCurrentAccountId() const
{
    return currentAccountId;
}

const DynamicArray<int>& Session::getOpenAccountIds() const
{
    return openAccountIds;
}

bool Session::isOpen(int accountId) const
{
    for (std::size_t i = 0; i < openAccountIds.size(); i++)
    {
        if (openAccountIds[i] == accountId)
        {
            return true;
        }
    }
    return false;
}
