#pragma once

#include "core/DynamicArray.h"

// Session remembers WHO IS SIGNED IN for the whole run (features A2 and A7).
//
// There is exactly one Session object. It is created and owned by the
// Application and handed to the screens and managers by reference, so it
// is NOT a global variable: everything that needs to know "who is signed
// in?" is given the same object and asks it.
//
// It only stores account Ids (numbers), never Account objects or pointers,
// so it does not need to know anything about the model classes and stays
// in the core layer.
//
// Feature A7 (switch account): several accounts can be "open" at once.
// Switching between open accounts does not ask for the password again.
class Session
{
public:
    static const int NO_ACCOUNT = -1;

    Session();

    // Signs an account in: it becomes the current account and is added to
    // the open accounts (if it is not already there).
    void logIn(int accountId);

    // Signs the current account out and closes it. If other accounts are
    // still open, the first of them becomes current; otherwise nobody is
    // signed in any more.
    void logOut();

    // Makes another OPEN account the current one. Returns false if that
    // account is not open (then nothing changes).
    bool switchTo(int accountId);

    // Removes an account completely (used when an account is deleted).
    void forget(int accountId);

    bool isSignedIn() const;
    int getCurrentAccountId() const;
    const DynamicArray<int>& getOpenAccountIds() const;
    bool isOpen(int accountId) const;

private:
    int currentAccountId;
    DynamicArray<int> openAccountIds;
};
