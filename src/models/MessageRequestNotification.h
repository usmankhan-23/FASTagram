#pragma once

#include "models/Notification.h"

// M5: someone you do not follow sent you a message request.
// Click: opens the message requests inbox.
class MessageRequestNotification : public Notification
{
public:
    MessageRequestNotification(int recipientId, int actorId, int postId);
    MessageRequestNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
