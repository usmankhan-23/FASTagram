#pragma once

#include "models/Notification.h"

// M4: someone reacted to one of your messages. Click: opens the chat.
class MessageReactionNotification : public Notification
{
public:
    MessageReactionNotification(int recipientId, int actorId, int postId);
    MessageReactionNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
