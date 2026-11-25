#include "core/EventHub.h"

void EventHub::addListener(InteractionListener* listener)
{
    listeners.push_back(listener);
}

void EventHub::publish(const InteractionEvent& event)
{
    for (std::size_t i = 0; i < listeners.size(); i++)
    {
        listeners[i]->onEvent(event);
    }
}
