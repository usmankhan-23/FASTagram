#pragma once

#include <cstdint>
#include <string>

#include "core/NotificationNavigator.h"
#include "core/Serializable.h"
#include "core/Time.h"

// Notification is the ABSTRACT BASE of every notification (features N1, N2).
//
// Family (each in its own files), one kind per event:
//   LikeNotification, CommentLikeNotification, CommentNotification,
//   ReplyNotification, MentionNotification, FollowNotification,
//   FollowRequestNotification, RequestAcceptedNotification, NoticeNotification
//
// POLYMORPHISM: each kind answers getText(), getIconName() and onClick() in
// its own way, so the Notifications screen draws and clicks every kind
// through Notification* without asking which kind it is.
//
// Each record refers to accounts and posts BY ID (stored in notifications.dat).
// The read flag is part of the record (N2).
class Notification : public Serializable
{
public:
    static const std::uint8_t TAG_LIKE = 1;
    static const std::uint8_t TAG_COMMENT_LIKE = 2;
    static const std::uint8_t TAG_COMMENT = 3;
    static const std::uint8_t TAG_REPLY = 4;
    static const std::uint8_t TAG_MENTION = 5;
    static const std::uint8_t TAG_FOLLOW = 6;
    static const std::uint8_t TAG_FOLLOW_REQUEST = 7;
    static const std::uint8_t TAG_REQUEST_ACCEPTED = 8;
    static const std::uint8_t TAG_NOTICE = 9;
    static const std::uint8_t TAG_STORY_REACTION = 10;     // S2
    static const std::uint8_t TAG_STORY_REPLY = 11;        // S4
    static const std::uint8_t TAG_MESSAGE_REACTION = 12;   // M4
    static const std::uint8_t TAG_MESSAGE_REQUEST = 13;    // M5
    static const std::uint8_t TAG_CAMPUS = 14;             // events, marketplace, rooms, lost and found, moderation

    ~Notification() override;

    Notification(const Notification&) = delete;
    Notification& operator=(const Notification&) = delete;

    virtual std::uint8_t getTypeTag() const = 0;
    // The text after the actor's name, e.g. "liked your post."
    virtual std::string getText() const = 0;
    // Which icon to draw: "heart", "comment", "user", "megaphone", "check", "send".
    virtual std::string getIconName() const = 0;
    // N1: what happens when it is clicked.
    virtual void onClick(NotificationNavigator& navigator) const = 0;

    int getId() const;
    int getRecipientId() const;
    int getActorId() const;
    int getPostId() const;      // -1 if it is not about a post
    Time getCreatedAt() const;
    bool isRead() const;
    void markRead();            // N2 (the NotificationManager calls it)

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

protected:
    Notification(int recipientId, int actorId, int postId);   // new (takes the next Id)
    Notification();                                           // for loading

private:
    static int nextId;

    int id;
    int recipientId;
    int actorId;
    int postId;
    Time createdAt;
    bool readFlag;
};
