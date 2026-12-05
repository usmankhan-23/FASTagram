#pragma once

#include "models/Notification.h"

// S2: someone reacted to your story. Click: opens your stories (viewers and reactions).
class StoryReactionNotification : public Notification
{
public:
    StoryReactionNotification(int recipientId, int actorId, int postId);
    StoryReactionNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
