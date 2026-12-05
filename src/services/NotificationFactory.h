#pragma once

#include <cstdint>

#include "core/InteractionEvent.h"
#include "models/Notification.h"

// NotificationFactory decides WHICH Notification class to create:
//   - from an event (a like becomes a LikeNotification, a follow a
//     FollowNotification, ...); events that make no notification give nullptr;
//   - from a type tag when loading notifications.dat (D1).
// The caller OWNS the returned object.
class NotificationFactory
{
public:
    static Notification* createForEvent(const InteractionEvent& event, int recipientId);

    // Reports a file error (ErrorState) for an unknown tag.
    static Notification* createEmpty(std::uint8_t typeTag);
};
