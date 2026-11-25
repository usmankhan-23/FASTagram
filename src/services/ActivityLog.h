#pragma once

#include "core/InteractionListener.h"
#include "services/TextStore.h"

// ActivityLog writes every important action to activity.log (feature N3).
//
// It is a LISTENER: it hears every event published on the EventHub and
// appends one line per event. No screen ever tells it what to write.
class ActivityLog : public InteractionListener
{
public:
    explicit ActivityLog(const TextStore& textStore);

    void onEvent(const InteractionEvent& event) override;

private:
    const TextStore& text;
};
