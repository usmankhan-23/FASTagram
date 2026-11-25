#pragma once

#include "models/Notification.h"

// X2: a new notice was published. Click: opens the notice.
class NoticeNotification : public Notification
{
public:
    NoticeNotification(int recipientId, int actorId, int postId);
    NoticeNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
