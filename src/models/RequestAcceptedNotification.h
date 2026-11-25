#pragma once

#include "models/Notification.h"

// R6: your follow request was accepted. Click: opens their profile.
class RequestAcceptedNotification : public Notification
{
public:
    RequestAcceptedNotification(int recipientId, int actorId, int postId);
    RequestAcceptedNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
