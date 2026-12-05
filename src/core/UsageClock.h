#pragma once

#include "core/DynamicArray.h"

#include "core/UsageListener.h"

// UsageClock - feature T5 (usage reminder).
//
// It adds up how long the program has been in use during THIS run. When the
// chosen limit (for example 30 minutes) is reached it announces it to its
// listeners ONCE, and then starts counting the next interval from zero, so
// the reminder comes back every 30 minutes - never on every frame.
//
// The time is not saved: every start of FASTagram begins at zero, so time
// when the program is not running never counts. The Application does not
// tick the clock while the window is minimised, and very long frames (for
// example while a Windows dialog blocks the program) are ignored.
//
// The limit itself is a setting in config.txt (usage_limit_minutes); 0 = off.
//
// OWNERSHIP: the clock does NOT own its listeners (the Application does).
class UsageClock
{
public:
    static const int MAX_LIMIT_MINUTES = 600;   // 10 hours

    UsageClock();

    // 0 = no reminder. Values below 0 become 0, values above the maximum
    // become the maximum. Changing the limit starts counting again.
    void setLimitMinutes(int minutes);
    int getLimitMinutes() const;

    void addListener(UsageListener* listener);

    // Called once per frame with the frame's length in seconds.
    void tick(float seconds);

    // Seconds counted towards the next reminder (for tests and display).
    float getSecondsCounted() const;

private:
    static const float LONGEST_FRAME_SECONDS;   // longer frames are a pause, not use

    int limitMinutes;
    float secondsCounted;
    DynamicArray<UsageListener*> listeners;
};
