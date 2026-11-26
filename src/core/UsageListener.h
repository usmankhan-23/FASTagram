#pragma once

// UsageListener is an ABSTRACT INTERFACE for feature T5 (usage reminder).
// Any class that wants to hear "the chosen time in the program has passed"
// derives from it and writes its own onUsageLimitReached().
//
// The UsageClock keeps a list of UsageListener* and calls each of them when
// the time is up: the clock ANNOUNCES ITSELF to whoever listens (handbook
// T5), and it never needs to know who they are. In FASTagram the
// ScreenManager listens and shows the reminder.
class UsageListener
{
public:
    virtual ~UsageListener() = default;
    virtual void onUsageLimitReached(int minutesUsed) = 0;
};
