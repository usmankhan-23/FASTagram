#pragma once

#include "core/InteractionEvent.h"

// InteractionListener is an ABSTRACT INTERFACE: any class that wants to
// hear about events derives from it and writes its own onEvent().
//
// Listeners in FASTagram:
//   - NotificationManager : likes, comments, follows ... become notifications (N1)
//   - ActivityLog         : every event becomes one line of activity.log (N3)
//   - the other managers  : clean up their records when a post or account
//                           is deleted (handbook section 7)
//
// POLYMORPHISM: the EventHub keeps a list of InteractionListener* and calls
// onEvent() on each; the right version runs for each kind of listener.
class InteractionListener
{
public:
    virtual ~InteractionListener() = default;
    virtual void onEvent(const InteractionEvent& event) = 0;
};
