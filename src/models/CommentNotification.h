#pragma once

#include "models/Notification.h"

// I2: someone commented on your post. Click: opens the post.
class CommentNotification : public Notification
{
public:
    CommentNotification(int recipientId, int actorId, int postId);
    CommentNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
