#include "core/UsageClock.h"

const float UsageClock::LONGEST_FRAME_SECONDS = 1.0f;

UsageClock::UsageClock()
    : limitMinutes(0),
      secondsCounted(0.0f)
{
}

void UsageClock::setLimitMinutes(int minutes)
{
    if (minutes < 0)
    {
        minutes = 0;
    }
    if (minutes > MAX_LIMIT_MINUTES)
    {
        minutes = MAX_LIMIT_MINUTES;
    }
    limitMinutes = minutes;
    secondsCounted = 0.0f;   // a new limit starts a new interval
}

int UsageClock::getLimitMinutes() const
{
    return limitMinutes;
}

void UsageClock::addListener(UsageListener* listener)
{
    if (listener != nullptr)
    {
        listeners.push_back(listener);
    }
}

void UsageClock::tick(float seconds)
{
    if (limitMinutes <= 0)
    {
        return;   // reminder switched off
    }
    // A negative or very long frame means the program was not really in use
    // (for example a Windows dialog blocked it), so it does not count.
    if (seconds <= 0.0f || seconds > LONGEST_FRAME_SECONDS)
    {
        return;
    }

    secondsCounted += seconds;
    if (secondsCounted >= limitMinutes * 60.0f)
    {
        secondsCounted = 0.0f;   // the next interval starts now: one reminder per interval
        for (std::size_t i = 0; i < listeners.size(); i++)
        {
            listeners[i]->onUsageLimitReached(limitMinutes);
        }
    }
}

float UsageClock::getSecondsCounted() const
{
    return secondsCounted;
}
