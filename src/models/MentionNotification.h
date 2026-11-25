#pragma once

#include "models/Notification.h"

// P6: someone wrote your @name. Click: opens the post.
class MentionNotification : public Notification
{
public:
    MentionNotification(int recipientId, int actorId, int postId);
    MentionNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
