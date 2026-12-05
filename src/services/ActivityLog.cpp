#include "services/ActivityLog.h"

#include <iostream>

#include "core/ErrorState.h"

ActivityLog::ActivityLog(const TextStore& textStore)
    : text(textStore)
{
}

void ActivityLog::onEvent(const InteractionEvent& event)
{
    bool errorBefore = ErrorState::hasError();
    text.appendActivity(event);
    if (!errorBefore && ErrorState::hasError())
    {
        // A log that cannot be written must not stop the action itself: the
        // problem has been printed (by ErrorState) and is dropped here.
        ErrorState::clear();
    }
}
