#pragma once

#include "models/Notification.h"

// R2: someone followed you. Click: opens their profile.
class FollowNotification : public Notification
{
public:
    FollowNotification(int recipientId, int actorId, int postId);
    FollowNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
