#pragma once

#include "models/Notification.h"

// I3: someone liked your comment. Click: opens the post.
class CommentLikeNotification : public Notification
{
public:
    CommentLikeNotification(int recipientId, int actorId, int postId);
    CommentLikeNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
};
