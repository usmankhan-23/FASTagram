#pragma once

#include "models/Notification.h"

// I2: someone replied to your comment. Click: opens the post.
class ReplyNotification : public Notification
{
public:
    ReplyNotification(int recipientId, int actorId, int postId);
    ReplyNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
