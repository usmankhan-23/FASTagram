#include "services/ActivityLog.h"

#include <iostream>

#include "core/FileException.h"

ActivityLog::ActivityLog(const TextStore& textStore)
    : text(textStore)
{
}

void ActivityLog::onEvent(const InteractionEvent& event)
{
    try
    {
        text.appendActivity(event);
    }
    catch (const FileException& problem)
    {
        // A log that cannot be written must not stop the action itself.
        std::cout << "[FASTagram] " << problem.what() << std::endl;
    }
}
