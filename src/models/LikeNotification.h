#pragma once

#include "models/Notification.h"

// I1: someone liked your post. Click: opens the post.
class LikeNotification : public Notification
{
public:
    LikeNotification(int recipientId, int actorId, int postId);
    LikeNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
