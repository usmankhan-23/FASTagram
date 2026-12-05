#include "models/DeliveryStatus.h"

#include "core/ErrorState.h"

DeliveryStatus::DeliveryStatus()
    : state(SENT)
{
}

DeliveryStatus::State DeliveryStatus::getState() const
{
    return state;
}

void DeliveryStatus::markDelivered()
{
    if (state == SENT)
    {
        state = DELIVERED;
    }
}

void DeliveryStatus::markSeen()
{
    state = SEEN;
}

int DeliveryStatus::getTickCount() const
{
    if (state == SENT)
    {
        return 1;
    }
    return 2;
}

bool DeliveryStatus::isHighlighted() const
{
    return state == SEEN;
}

std::string DeliveryStatus::getLabel() const
{
    switch (state)
    {
    case SENT:      return "Sent";
    case DELIVERED: return "Delivered";
    case SEEN:      return "Seen";
    }
    return "";
}

std::uint8_t DeliveryStatus::toNumber() const
{
    return static_cast<std::uint8_t>(state);
}

DeliveryStatus DeliveryStatus::fromNumber(std::uint8_t number)
{
    if (number > SEEN)
    {
        ErrorState::report(ErrorState::FILE, "messages.dat: a message has a damaged delivery status.");
        return DeliveryStatus();
    }
    DeliveryStatus status;
    status.state = static_cast<State>(number);
    return status;
}
