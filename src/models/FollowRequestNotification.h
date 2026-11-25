#pragma once

#include "models/Notification.h"

// R6: someone asked to follow your private account. Click: opens the request list.
class FollowRequestNotification : public Notification
{
public:
    FollowRequestNotification(int recipientId, int actorId, int postId);
    FollowRequestNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
