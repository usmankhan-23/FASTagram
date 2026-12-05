#pragma once

#include "models/Notification.h"

// S4: someone replied to your story (the reply is in your chat with them).
// Click: opens that chat.
class StoryReplyNotification : public Notification
{
public:
    StoryReplyNotification(int recipientId, int actorId, int postId);
    StoryReplyNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
