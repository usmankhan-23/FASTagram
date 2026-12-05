#pragma once

#include <cstdint>
#include <string>

// DeliveryStatus is a small VALUE CLASS for a message's state (feature M3):
//     SENT  ->  DELIVERED  ->  SEEN
// It only moves FORWARD, through the defined steps markDelivered() and
// markSeen(). And it is the STATE - not the screen - that decides what is
// drawn: one grey tick, two grey ticks, or two coloured ticks.
class DeliveryStatus
{
public:
    enum State { SENT = 0, DELIVERED = 1, SEEN = 2 };

    DeliveryStatus();

    State getState() const;
    void markDelivered();      // SENT -> DELIVERED (no change otherwise)
    void markSeen();           // SENT/DELIVERED -> SEEN

    // What to draw:
    int getTickCount() const;           // 1 for sent, 2 for delivered and seen
    bool isHighlighted() const;         // true when seen (ticks in the accent colour)
    std::string getLabel() const;       // "Sent", "Delivered", "Seen"

    std::uint8_t toNumber() const;
    static DeliveryStatus fromNumber(std::uint8_t number);   // reports a file error (ErrorState)

private:
    State state;
};
