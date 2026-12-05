#pragma once

#include "core/DynamicArray.h"

#include "core/InteractionEvent.h"
#include "core/InteractionListener.h"

// EventHub passes every InteractionEvent on to all registered listeners.
//
// A manager that did something calls  eventHub.publish(event);  and does
// not need to know who is listening. New listeners can be added without
// changing the managers that publish events.
//
// OWNERSHIP: the hub does NOT own its listeners. They are owned by the
// Application, which registers them at startup and outlives the hub's use.
class EventHub
{
public:
    void addListener(InteractionListener* listener);
    void publish(const InteractionEvent& event);

private:
    DynamicArray<InteractionListener*> listeners;
};
